// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QQuickFramebufferObject>
#include <QtQml/qqmlregistration.h>

#include <mpv/client.h>
#include <mpv/render_gl.h>

class MpvRenderer;

// QML item that renders libmpv video through the OpenGL render API.
class MpvObject : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool paused READ paused NOTIFY pausedChanged)
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY durationChanged)
    Q_PROPERTY(QString mediaTitle READ mediaTitle NOTIFY mediaTitleChanged)
    Q_PROPERTY(double speed READ speed NOTIFY speedChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY mutedChanged)
    Q_PROPERTY(double volume READ volume NOTIFY volumeChanged)

public:
    explicit MpvObject(QQuickItem *parent = nullptr);
    ~MpvObject() override;

    Renderer *createRenderer() const override;

    bool paused() const { return m_paused; }
    double position() const { return m_position; }
    double duration() const { return m_duration; }
    QString mediaTitle() const { return m_mediaTitle; }
    double speed() const { return m_speed; }
    bool muted() const { return m_muted; }
    double volume() const { return m_volume; }

    Q_INVOKABLE void play(const QString &url);
    // Video and audio as two separate streams (YouTube adaptive formats); audioUrl may be empty.
    Q_INVOKABLE void playStreams(const QString &videoUrl, const QString &audioUrl, const QString &title, double startAt = 0);
    Q_INVOKABLE void addSubtitle(const QString &url, const QString &title, const QString &lang); // loads and selects it
    Q_INVOKABLE void disableSubtitles();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void togglePause();
    Q_INVOKABLE void seekRelative(double seconds);
    Q_INVOKABLE void addVolume(int delta);
    Q_INVOKABLE void setSpeed(double speed);
    Q_INVOKABLE void setOption(const QString &name, const QString &value); // any mpv property, e.g. sub-scale
    Q_INVOKABLE void setTitle(const QString &title);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void setLoop(bool on);
    Q_INVOKABLE void cycleSubtitles();
    Q_INVOKABLE void seekAbsolute(double seconds);

signals:
    void pausedChanged();
    void positionChanged();
    void durationChanged();
    void mediaTitleChanged();
    void speedChanged();
    void mutedChanged();
    void volumeChanged();
    void mpvEvents();
    void videoReconfig();
    void playbackFinished(); // the file played to its end (not stopped, not an error)

private slots:
    void doUpdate();
    void onRenderContextReady();
    void onBlackOutput();
    void handleMpvEvents();

private:
    friend class MpvRenderer;
    static void onMpvUpdate(void *ctx);
    static void onMpvWakeup(void *ctx);

    void command(const QStringList &args);
    void load(const QStringList &loadCommand);

    mpv_handle *m_mpv = nullptr;
    mpv_render_context *m_renderContext = nullptr;
    bool m_renderReady = false; // the first render call has run, so files may be loaded
    QStringList m_pendingLoad; // loadfile command held back until the GL render context exists
    bool m_paused = false;
    std::atomic<bool> m_voConfigured{false}; // read by the render thread
    bool m_loadedOnce = false;
    double m_position = 0.0;
    double m_duration = 0.0;
    QString m_mediaTitle;
    double m_speed = 1.0;
    bool m_muted = false;
    double m_volume = 100.0;
};
