// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MpvObject.h"
#include "SettingsController.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QMetaObject>
#include <QOpenGLContext>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QTimer>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>

#include <stdexcept>
#include <utility>

namespace {

void *getProcAddress(void *ctx, const char *name)
{
    auto *glctx = static_cast<QOpenGLContext *>(ctx);
    if (!glctx)
        return nullptr;
    return reinterpret_cast<void *>(glctx->getProcAddress(name));
}

} // namespace

class MpvRenderer : public QQuickFramebufferObject::Renderer
{
public:
    explicit MpvRenderer(MpvObject *obj) : m_obj(obj) {}

    QOpenGLFramebufferObject *createFramebufferObject(const QSize &size) override
    {
        // The render context must be created on the render thread with the GL context current.
        if (!m_obj->m_renderContext) {
            mpv_opengl_init_params glInit{getProcAddress, QOpenGLContext::currentContext()};
            mpv_render_param params[] = {
                {MPV_RENDER_PARAM_API_TYPE, const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
                {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &glInit},
                {MPV_RENDER_PARAM_INVALID, nullptr}};
            if (mpv_render_context_create(&m_obj->m_renderContext, m_obj->m_mpv, params) < 0)
                throw std::runtime_error("failed to initialize mpv GL context");
            mpv_render_context_set_update_callback(m_obj->m_renderContext, MpvObject::onMpvUpdate, m_obj);
        }
        return QQuickFramebufferObject::Renderer::createFramebufferObject(size);
    }

    void render() override
    {
        QOpenGLFramebufferObject *fbo = framebufferObject();
        mpv_opengl_fbo mpfbo{static_cast<int>(fbo->handle()), fbo->width(), fbo->height(), 0};
        int flipY = 0;
        mpv_render_param params[] = {
            {MPV_RENDER_PARAM_OPENGL_FBO, &mpfbo},
            {MPV_RENDER_PARAM_FLIP_Y, &flipY},
            {MPV_RENDER_PARAM_INVALID, nullptr}};
        m_obj->window()->beginExternalCommands();
        // Start from Qt Quick's neutral state: scissor, blend, depth, colour mask etc. left over from the scene graph
        // would otherwise leak into mpv's drawing.
        QQuickOpenGLUtils::resetOpenGLState();
        // Qt Quick leaves buffers and pixel-store state bound (effects, glyph caches); that makes
        // mpv's texture uploads fail with INVALID_OPERATION, so start from a clean slate.
        if (QOpenGLFunctions *gl = QOpenGLContext::currentContext()->functions()) {
            gl->glBindBuffer(0x88EC /* GL_PIXEL_UNPACK_BUFFER */, 0);
            gl->glBindBuffer(GL_ARRAY_BUFFER, 0);
            gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
            gl->glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
            // The rest of the unpack state: Qt's texture uploads may leave any of it set, which corrupts mpv's plane uploads.
            for (const GLenum pname : {GLenum(0x0CF2) /* ROW_LENGTH */, GLenum(0x0CF3) /* SKIP_ROWS */, GLenum(0x0CF4) /* SKIP_PIXELS */,
                                       GLenum(0x806D) /* SKIP_IMAGES */, GLenum(0x806E) /* IMAGE_HEIGHT */})
                gl->glPixelStorei(pname, 0);
            gl->glPixelStorei(0x0D00 /* SWAP_BYTES */, 0);
            gl->glPixelStorei(0x0D01 /* LSB_FIRST */, 0);
            gl->glActiveTexture(GL_TEXTURE0);
            // Qt Quick leaves an error flag (INVALID_OPERATION) set; mpv checks glGetError after creating its textures
            // and would blame itself for it, so drain the queue first.
            for (int i = 0; i < 16 && gl->glGetError() != GL_NO_ERROR; ++i) {}
        }
        // libmpv requires update() after each update callback; it also tells whether a new video frame is ready.
        // Until the video output is configured the pending frame must stay pending: consuming it here while only
        // clearing the target can leave mpv waiting for a render that never comes (video stuck on "loading").
        const bool voReady = m_obj->m_voConfigured.load();
        const uint64_t flags = voReady ? mpv_render_context_update(m_obj->m_renderContext) : 0;
        ++m_renderCalls;
        // Drawing before the video output is configured (between loadfile and the first reconfig) leaves mpv's GL
        // pipeline in a state where the whole playback then comes out black, so until then only clear the target.
        if (voReady) {
            mpv_render_context_render(m_obj->m_renderContext, params);
        } else if (QOpenGLFunctions *gl = QOpenGLContext::currentContext()->functions()) {
            gl->glBindFramebuffer(GL_FRAMEBUFFER, fbo->handle());
            gl->glClearColor(0.f, 0.f, 0.f, 1.f);
            gl->glClear(GL_COLOR_BUFFER_BIT);
        }
        // Self-healing for GL stacks where the planar YUV path renders black (seen on Mesa llvmpipe): when frames keep
        // arriving but the target stays completely dark for several seconds, ask the GUI thread to convert frames to
        // RGBA before upload, which does not trigger it.
        if (m_frameSeenCount >= 0 && m_obj->m_voConfigured.load() && (flags & MPV_RENDER_UPDATE_FRAME)
            && ++m_frameSeenCount % 15 == 0) {
            bool anyLit = false;
            if (QOpenGLFunctions *gl = QOpenGLContext::currentContext()->functions()) {
                gl->glBindFramebuffer(GL_FRAMEBUFFER, fbo->handle());
                for (int yi = 1; yi < 8 && !anyLit; ++yi)
                    for (int xi = 1; xi < 8 && !anyLit; ++xi) {
                        unsigned char px[4] = {0, 0, 0, 0};
                        gl->glReadPixels(fbo->width() * xi / 8, fbo->height() * yi / 8, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
                        anyLit = px[0] + px[1] + px[2] > 24;
                    }
            }
            m_darkStreak = anyLit ? 0 : m_darkStreak + 1;
            if (m_darkStreak >= 6) {
                m_frameSeenCount = -1; // only once per renderer
                QMetaObject::invokeMethod(m_obj, "onBlackOutput", Qt::QueuedConnection);
            }
        }
        m_obj->window()->endExternalCommands();
        QQuickOpenGLUtils::resetOpenGLState();
        // Only now may a file be loaded: when mpv's first render call already coincides with the first video frame,
        // the picture can come out black for the whole playback.
        if (!m_renderedOnce) {
            m_renderedOnce = true;
            QMetaObject::invokeMethod(m_obj, "onRenderContextReady", Qt::QueuedConnection);
        }
    }

private:
    MpvObject *m_obj;
    bool m_renderedOnce = false;
    int m_frameSeenCount = 0; // video frames rendered; -1 once the black-output workaround has been requested
    int m_darkStreak = 0;
    int m_renderCalls = 0;
};

MpvObject::MpvObject(QQuickItem *parent) : QQuickFramebufferObject(parent)
{
    m_mpv = mpv_create();
    if (!m_mpv)
        throw std::runtime_error("could not create mpv context");

    mpv_set_option_string(m_mpv, "terminal", "no");
    // Debug aid: SINGEEICHETV_MPV_LOG=/path/to/file writes mpv's verbose log there.
    const QByteArray logPath = qgetenv("SINGEEICHETV_MPV_LOG");
    if (!logPath.isEmpty()) {
        mpv_set_option_string(m_mpv, "log-file", logPath.constData());
        mpv_set_option_string(m_mpv, "msg-level", "all=v");
    }
    // googlevideo stream URLs from the Android client are fetched with that client's user agent.
    mpv_set_option_string(m_mpv, "user-agent", "com.google.android.youtube/20.10.38 (Linux; U; Android 11) gzip");
    mpv_set_option_string(m_mpv, "vo", "libmpv");
    // Debug aid: SINGEEICHETV_MPV_OPTS="key=value,key=value" sets extra mpv options.
    for (const QByteArray &pair : qgetenv("SINGEEICHETV_MPV_OPTS").split(',')) {
        const int eq = pair.indexOf('=');
        if (eq > 0)
            mpv_set_option_string(m_mpv, pair.left(eq).constData(), pair.mid(eq + 1).constData());
    }
    // SINGEEICHETV_HWDEC overrides the hardware decoding mode (e.g. "no" on software-only GL such as a VM).
    QByteArray hwdec = qgetenv("SINGEEICHETV_HWDEC");
    if (hwdec.isEmpty())
        hwdec = SettingsController::storedHardwareDecoding() ? "auto-safe" : "no";
    mpv_set_option_string(m_mpv, "hwdec", hwdec.constData());
    // YouTube URLs are resolved by mpv's ytdl hook (yt-dlp) until the native InnerTube client lands.
    // SINGEEICHETV_NO_YTDL=1 disables the fallback entirely, to test the native stream path on its own.
    mpv_set_option_string(m_mpv, "ytdl", qEnvironmentVariableIsSet("SINGEEICHETV_NO_YTDL") ? "no" : "yes");
    // A yt-dlp shipped next to the application (the Windows zip does this) wins over one in PATH.
    for (const char *name : {"yt-dlp.exe", "yt-dlp"}) {
        const QString bundled = QDir(QCoreApplication::applicationDirPath()).filePath(QString::fromLatin1(name));
        if (QFileInfo::exists(bundled)) {
            const QByteArray opt = "ytdl_hook-ytdl_path=" + QDir::toNativeSeparators(bundled).toUtf8();
            mpv_set_option_string(m_mpv, "script-opts", opt.constData());
            break;
        }
    }
    // AV1 is skipped: it is rarely hardware decoded on TV boxes and very heavy in software.
    // SINGEEICHETV_YTDL_FORMAT overrides the selector for debugging.
    QByteArray format = qgetenv("SINGEEICHETV_YTDL_FORMAT");
    if (format.isEmpty())
        // HLS first: mpv cannot chunk the plain https streams, which YouTube refuses with 403 beyond the first megabytes.
        format = "bestvideo[protocol^=m3u8][height<=?1080][vcodec^=avc1]+bestaudio[protocol^=m3u8]"
                 "/bestvideo[protocol^=m3u8][height<=?1080][vcodec!*=av01]+bestaudio[protocol^=m3u8]"
                 "/bestvideo[height<=?1080][vcodec!*=av01]+bestaudio/best[height<=?1080]";
    mpv_set_option_string(m_mpv, "ytdl-format", format.constData());

    if (mpv_initialize(m_mpv) < 0)
        throw std::runtime_error("could not initialize mpv");

    mpv_observe_property(m_mpv, 0, "vo-configured", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "pause", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "time-pos", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "duration", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "media-title", MPV_FORMAT_STRING);
    mpv_observe_property(m_mpv, 0, "speed", MPV_FORMAT_DOUBLE);
    mpv_observe_property(m_mpv, 0, "mute", MPV_FORMAT_FLAG);
    mpv_observe_property(m_mpv, 0, "volume", MPV_FORMAT_DOUBLE);

    // Connect first: mpv calls the wakeup callback once and stays silent until the events are read, and the property
    // observers above already queued some, so a callback that fires before the connect would lose them for good.
    connect(this, &MpvObject::mpvEvents, this, &MpvObject::handleMpvEvents, Qt::QueuedConnection);
    connect(this, &MpvObject::videoReconfig, this, &MpvObject::doUpdate, Qt::QueuedConnection);

    mpv_set_wakeup_callback(m_mpv, MpvObject::onMpvWakeup, this);
}

MpvObject::~MpvObject()
{
    if (m_renderContext) {
        mpv_render_context_free(m_renderContext);
        m_renderContext = nullptr;
    }
    mpv_terminate_destroy(m_mpv);
}

QQuickFramebufferObject::Renderer *MpvObject::createRenderer() const
{
    window()->setPersistentGraphics(true);
    window()->setPersistentSceneGraph(true);
    return new MpvRenderer(const_cast<MpvObject *>(this));
}

void MpvObject::onMpvUpdate(void *ctx)
{
    QMetaObject::invokeMethod(static_cast<MpvObject *>(ctx), "doUpdate", Qt::QueuedConnection);
}

void MpvObject::onMpvWakeup(void *ctx)
{
    emit static_cast<MpvObject *>(ctx)->mpvEvents();
}

void MpvObject::doUpdate()
{
    update();
}

void MpvObject::handleMpvEvents()
{
    while (m_mpv) {
        mpv_event *ev = mpv_wait_event(m_mpv, 0);
        if (ev->event_id == MPV_EVENT_NONE)
            break;
        if (ev->event_id == MPV_EVENT_VIDEO_RECONFIG) {
            emit videoReconfig();
        } else if (ev->event_id == MPV_EVENT_END_FILE) {
            if (static_cast<mpv_event_end_file *>(ev->data)->reason == MPV_END_FILE_REASON_EOF)
                emit playbackFinished();
        } else if (ev->event_id == MPV_EVENT_PROPERTY_CHANGE) {
            auto *prop = static_cast<mpv_event_property *>(ev->data);
            if (prop->format == MPV_FORMAT_FLAG && qstrcmp(prop->name, "vo-configured") == 0) {
                m_voConfigured = *static_cast<int *>(prop->data) != 0;
                update(); // draw the first frame as soon as the output is ready
            } else if (prop->format == MPV_FORMAT_FLAG && qstrcmp(prop->name, "pause") == 0) {
                m_paused = *static_cast<int *>(prop->data) != 0;
                emit pausedChanged();
            } else if (prop->format == MPV_FORMAT_DOUBLE && qstrcmp(prop->name, "time-pos") == 0) {
                m_position = *static_cast<double *>(prop->data);
                emit positionChanged();
            } else if (prop->format == MPV_FORMAT_DOUBLE && qstrcmp(prop->name, "duration") == 0) {
                m_duration = *static_cast<double *>(prop->data);
                emit durationChanged();
            } else if (prop->format == MPV_FORMAT_STRING && qstrcmp(prop->name, "media-title") == 0) {
                m_mediaTitle = QString::fromUtf8(*static_cast<char **>(prop->data));
                emit mediaTitleChanged();
            } else if (prop->format == MPV_FORMAT_DOUBLE && qstrcmp(prop->name, "speed") == 0) {
                m_speed = *static_cast<double *>(prop->data);
                emit speedChanged();
            } else if (prop->format == MPV_FORMAT_FLAG && qstrcmp(prop->name, "mute") == 0) {
                m_muted = *static_cast<int *>(prop->data) != 0;
                emit mutedChanged();
            } else if (prop->format == MPV_FORMAT_DOUBLE && qstrcmp(prop->name, "volume") == 0) {
                m_volume = *static_cast<double *>(prop->data);
                emit volumeChanged();
            }
        }
    }
}

void MpvObject::command(const QStringList &args)
{
    QList<QByteArray> raw;
    raw.reserve(args.size());
    for (const QString &a : args)
        raw.append(a.toUtf8());
    QList<const char *> argv;
    argv.reserve(raw.size() + 1);
    for (const QByteArray &a : raw)
        argv.append(a.constData());
    argv.append(nullptr);
    mpv_command_async(m_mpv, 0, argv.data());
}

void MpvObject::play(const QString &url)
{
    load({QStringLiteral("loadfile"), url});
}

void MpvObject::playStreams(const QString &videoUrl, const QString &audioUrl, const QString &title, double startAt)
{
    // Option values use mpv's "%length%value" form so commas and quotes in URLs and titles need no escaping.
    const auto opt = [](const char *key, const QString &value) {
        return QStringLiteral("%1=%%2%%3").arg(QLatin1String(key)).arg(value.toUtf8().size()).arg(value);
    };
    QStringList options;
    if (!audioUrl.isEmpty())
        options << opt("audio-file", audioUrl);
    if (!title.isEmpty())
        options << opt("force-media-title", title);
    if (startAt > 1)
        options << QStringLiteral("start=%1").arg(startAt, 0, 'f', 1);
    load({QStringLiteral("loadfile"), videoUrl, QStringLiteral("replace"), QStringLiteral("-1"), options.join(',')});
}

void MpvObject::load(const QStringList &loadCommand)
{
    // mpv fails its video output for good when a file is loaded before the render context exists, so wait.
    // The context is created on the first rendered frame, i.e. only once the item is visible.
    if (!m_renderReady) {
        m_pendingLoad = loadCommand;
        return;
    }
    // Replacing a running file in place leaves some GL stacks (Mesa llvmpipe) with striped or black output, so
    // let the old file end and the video output settle before the next one starts.
    if (m_loadedOnce) {
        command({QStringLiteral("stop")});
        QTimer::singleShot(300, this, [this, loadCommand]() { command(loadCommand); });
    } else {
        command(loadCommand);
    }
    m_loadedOnce = true;
}

void MpvObject::onBlackOutput()
{
    qWarning("MpvObject: the video renders black although frames arrive; converting frames to RGBA as a workaround");
    command({QStringLiteral("vf"), QStringLiteral("set"), QStringLiteral("format=rgba")});
}

void MpvObject::onRenderContextReady()
{
    m_renderReady = true;
    if (m_pendingLoad.isEmpty())
        return;
    command(std::exchange(m_pendingLoad, QStringList()));
    m_loadedOnce = true;
}

void MpvObject::stop()
{
    command({QStringLiteral("stop")});
}

void MpvObject::togglePause()
{
    command({QStringLiteral("cycle"), QStringLiteral("pause")});
}

void MpvObject::seekRelative(double seconds)
{
    command({QStringLiteral("seek"), QString::number(seconds), QStringLiteral("relative")});
}

void MpvObject::setOption(const QString &name, const QString &value)
{
    command({QStringLiteral("set"), name, value});
}

void MpvObject::setSpeed(double speed)
{
    command({QStringLiteral("set"), QStringLiteral("speed"), QString::number(speed)});
}

void MpvObject::setTitle(const QString &title)
{
    command({QStringLiteral("set"), QStringLiteral("force-media-title"), title});
}

void MpvObject::toggleMute()
{
    command({QStringLiteral("cycle"), QStringLiteral("mute")});
}

void MpvObject::setLoop(bool on)
{
    command({QStringLiteral("set"), QStringLiteral("loop-file"), on ? QStringLiteral("inf") : QStringLiteral("no")});
}

void MpvObject::cycleSubtitles()
{
    command({QStringLiteral("cycle"), QStringLiteral("sub")});
}

void MpvObject::addSubtitle(const QString &url, const QString &title, const QString &lang)
{
    // Caption URLs of YouTube answer in several formats; WebVTT is what mpv reads without extra parsing.
    command({QStringLiteral("sub-add"), url + QStringLiteral("&fmt=vtt"), QStringLiteral("select"), title, lang});
    command({QStringLiteral("set"), QStringLiteral("sub-visibility"), QStringLiteral("yes")});
}

void MpvObject::disableSubtitles()
{
    command({QStringLiteral("set"), QStringLiteral("sid"), QStringLiteral("no")});
}

void MpvObject::seekAbsolute(double seconds)
{
    command({QStringLiteral("seek"), QString::number(seconds), QStringLiteral("absolute")});
}
