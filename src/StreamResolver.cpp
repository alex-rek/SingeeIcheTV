// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The Android and iOS client profiles follow the values used by yt-dlp and youtubei.js. Their /player responses carry
// plain stream URLs (no signature cipher, no "n" throttling parameter), which is why no JS player is needed.
// Client versions go stale; update them here when YouTube starts rejecting them.
#include "StreamResolver.h"

#include "innertube/AuthParser.h"
#include "innertube/PlayerParser.h"
#include "innertube/TvClient.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QTimer>
#include <QFileInfo>
#include <QStandardPaths>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QNetworkRequest>

namespace {

struct ClientProfile
{
    const char *name;
    const char *version;
    int nameId; // X-YouTube-Client-Name
    const char *userAgent;
    QJsonObject extra; // extra "client" fields
};

const QList<ClientProfile> &profiles()
{
    static const QList<ClientProfile> list{
        {"ANDROID", "20.10.38", 3,
         "com.google.android.youtube/20.10.38 (Linux; U; Android 11) gzip",
         QJsonObject{{"androidSdkVersion", 30}, {"osName", "Android"}, {"osVersion", "11"}}},
        {"IOS", "20.10.4", 5,
         "com.google.ios.youtube/20.10.4 (iPhone16,2; U; CPU iOS 18_3_2 like Mac OS X;)",
         QJsonObject{{"deviceMake", "Apple"}, {"deviceModel", "iPhone16,2"}, {"osName", "iPhone"},
                     {"osVersion", "18.3.2.22D82"}}},
        // Safari's web client hands out HLS manifests for live streams without a proof-of-origin token.
        {"WEB", "2.20250925.01.00", 1,
         "Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/15.5 Safari/605.1.15,gzip(gfe)",
         QJsonObject{}},
    };
    return list;
}

} // namespace

StreamResolver::StreamResolver(QObject *parent) : QObject(parent)
{
    m_network.setTransferTimeout(20000);
}

void StreamResolver::storeFormats(const innertube::StreamChoice &choice)
{
    m_videoFormats.clear();
    m_audioFormats.clear();
    for (const auto &f : choice.videoFormats) m_videoFormats << QVariantMap{{"itag", f.itag}, {"label", f.label}};
    for (const auto &f : choice.audioFormats) m_audioFormats << QVariantMap{{"itag", f.itag}, {"label", f.label}};
    m_audioLanguages.clear();
    for (const auto &l : choice.audioLanguages)
        m_audioLanguages << QVariantMap{{"id", l.id}, {"lang", l.lang}, {"name", l.name}, {"isDefault", l.isDefault}};
    m_audioLanguage = choice.audioLanguage;
    m_videoItag = choice.videoItag;
    m_audioItag = choice.audioItag;
    emit formatsChanged();
}

void StreamResolver::resolve(const QString &videoId, int maxHeight, int videoItag, int audioItag, const QString &audioLanguage)
{
    cancel();
    m_wantVideoItag = videoItag;
    m_wantAudioItag = audioItag;
    m_wantAudioLanguage = audioLanguage;
    m_videoId = videoId;
    m_maxHeight = maxHeight;
    m_lastError.clear();
    m_live = false;
    m_token.clear();
    if (!m_details.isEmpty() || !m_captionTracks.isEmpty()) {
        m_details.clear();
        m_captionTracks.clear();
        emit detailsChanged();
    }
    // Signed out, YouTube refuses the direct stream URLs beyond the first megabytes (no PO token), so hand the video
    // to mpv's yt-dlp hook right away. Windows has no system yt-dlp: only when the zip's copy sits next to the exe.
#ifdef Q_OS_WIN
    const bool haveYtDlp = QFileInfo::exists(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("yt-dlp.exe")));
#else
    const bool haveYtDlp = true;
#endif
    const bool viaYtDlp = haveYtDlp && (!m_auth || !m_auth->signedIn());
    finish(!viaYtDlp);

    // The title comes from oEmbed, a small unauthenticated request that runs alongside stream resolution.
    if (m_titleReply) {
        m_titleReply->disconnect(this);
        m_titleReply->abort();
        m_titleReply->deleteLater();
    }
    QNetworkRequest titleRequest(QUrl(QStringLiteral("https://www.youtube.com/oembed?format=json&url=https%3A%2F%2Fwww.youtube.com%2Fwatch%3Fv%3D") + videoId));
    m_titleReply = m_network.get(titleRequest);
    connect(m_titleReply, &QNetworkReply::finished, this, [this, reply = m_titleReply, videoId]() {
        if (reply == m_titleReply)
            m_titleReply = nullptr;
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError || videoId != m_videoId)
            return;
        const QString title = QJsonDocument::fromJson(reply->readAll()).object().value("title").toString();
        if (!title.isEmpty())
            emit titleKnown(title);
    });

    if (viaYtDlp)
        fetchDetailsAnonymously(videoId);
    if (viaYtDlp) { // the title above still arrives, so the player does not show the bare URL
        QMetaObject::invokeMethod(this, [this]() { emit failed(QStringLiteral("signed out: using yt-dlp")); }, Qt::QueuedConnection);
        return;
    }
    if (m_auth && m_auth->signedIn())
        attemptTv();
    else
        attempt(0);
}

// yt-dlp plays the video, but the subtitle list and description come from the player response, which is otherwise only
// read on the signed-in path. The Android client answers anonymously with the caption tracks.
void StreamResolver::fetchDetailsAnonymously(const QString &videoId)
{
    const ClientProfile &p = profiles().first();
    QJsonObject client{{"clientName", p.name}, {"clientVersion", p.version}, {"hl", "ru"}, {"gl", "US"}};
    for (auto it = p.extra.begin(); it != p.extra.end(); ++it)
        client.insert(it.key(), it.value());
    const QJsonObject body{{"context", QJsonObject{{"client", client}}}, {"videoId", videoId}, {"contentCheckOk", true}, {"racyCheckOk", true}};
    QNetworkRequest request(QUrl(QStringLiteral("https://www.youtube.com/youtubei/v1/player?prettyPrint=false")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(p.userAgent));
    request.setRawHeader("X-YouTube-Client-Name", QByteArray::number(p.nameId));
    request.setRawHeader("X-YouTube-Client-Version", p.version);
    QNetworkReply *reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply, videoId]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError || videoId != m_videoId)
            return;
        readDetails(QJsonDocument::fromJson(reply->readAll()).object());
    });
}

void StreamResolver::setAuth(AuthController *auth)
{
    if (m_auth == auth)
        return;
    m_auth = auth;
    emit authChanged();
}

// The signed-in TVHTML5 client is the one SmartTube uses. Unlike the Android/iOS clients it is not capped at the
// first megabytes, but it may return ciphered formats or an "n" parameter that needs the player script.
void StreamResolver::readDetails(const QJsonObject &response)
{
    const QJsonObject video = response.value("videoDetails").toObject();
    m_details = {{QStringLiteral("title"), video.value("title").toString()},
                 {QStringLiteral("author"), video.value("author").toString()},
                 {QStringLiteral("channelId"), video.value("channelId").toString()},
                 {QStringLiteral("views"), video.value("viewCount").toString()},
                 {QStringLiteral("description"), video.value("shortDescription").toString()}};
    m_captionTracks.clear();
    const QJsonArray tracks = response.value("captions").toObject().value("playerCaptionsTracklistRenderer").toObject().value("captionTracks").toArray();
    for (const QJsonValue t : tracks) {
        QString label = t["name"]["simpleText"].toString();
        if (label.isEmpty())
            label = t["name"]["runs"][0]["text"].toString();
        if (label.isEmpty())
            label = t["languageCode"].toString();
        m_captionTracks.append(QVariantMap{{QStringLiteral("label"), label},
                                           {QStringLiteral("lang"), t["languageCode"].toString()},
                                           {QStringLiteral("url"), t["baseUrl"].toString()}});
    }
    emit detailsChanged();
}

void StreamResolver::attemptTv()
{
    const QString videoId = m_videoId;
    m_auth->withToken(
        [this, videoId](const QString &token) {
            if (videoId != m_videoId || !m_busy)
                return; // cancelled or superseded while the token was refreshed
            withSignatureTimestamp(
                [this, videoId, token](int sts) {
                    if (videoId != m_videoId || !m_busy)
                        return;
                    postTvPlayer(token, sts);
                },
                [this](const QString &message) {
                    m_lastError = message;
                    qWarning().noquote() << "StreamResolver: player script step failed:" << message;
                    attempt(0);
                });
        },
        [this](const QString &message) {
            m_lastError = message;
            qWarning().noquote() << "StreamResolver: sign-in token step failed:" << message;
            attempt(0);
        });
}

// The TV player endpoint insists on the player script's signatureTimestamp, and the n-parameter solver needs the script
// itself. Both change only when YouTube ships a new player, so they are kept: in memory, and on disk as the solver's
// preprocessed form (a small script, where parsing the 2.7 MB original costs seconds).
void StreamResolver::withSignatureTimestamp(const std::function<void(int)> &done, const std::function<void(const QString &)> &fail)
{
    if (m_signatureTimestamp > 0) {
        done(m_signatureTimestamp);
        return;
    }
    const auto fetch = [this, fail](const QString &url, const std::function<void(const QString &)> &next) {
        QNetworkRequest request{QUrl(url)};
        request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(innertube::kTvUserAgent));
        QNetworkReply *reply = m_network.get(request);
        m_reply = reply;
        connect(reply, &QNetworkReply::finished, this, [this, reply, next, fail]() {
            if (reply != m_reply) {
                reply->deleteLater();
                return;
            }
            m_reply = nullptr;
            reply->deleteLater();
            if (reply->error() != QNetworkReply::NoError) {
                fail(reply->errorString());
                return;
            }
            next(QString::fromUtf8(reply->readAll()));
        });
    };
    fetch(QStringLiteral("https://www.youtube.com/tv"), [this, fetch, done, fail](const QString &html) {
        const QString path = innertube::extractPlayerScriptPath(html);
        if (path.isEmpty()) {
            fail(QStringLiteral("The TV page has no player script"));
            return;
        }
        QFile cached(cacheFile(path));
        if (cached.open(QIODevice::ReadOnly)) {
            const QJsonObject o = QJsonDocument::fromJson(cached.readAll()).object();
            const int sts = o.value("sts").toInt();
            const QString pre = o.value("preprocessed").toString();
            if (sts > 0 && !pre.isEmpty()) {
                m_playerPath = path;
                m_signatureTimestamp = sts;
                m_preprocessed = pre;
                done(sts);
                return;
            }
        }
        fetch(QStringLiteral("https://www.youtube.com") + path, [this, path, done, fail](const QString &js) {
            m_playerPath = path;
            m_playerJs = js;
            m_signatureTimestamp = innertube::extractSignatureTimestamp(js);
            if (m_signatureTimestamp <= 0) {
                fail(QStringLiteral("The player script has no signatureTimestamp"));
                return;
            }
            done(m_signatureTimestamp);
        });
    });
}

QString StreamResolver::cacheFile(const QString &playerPath) const
{
    const QDir appDir(QCoreApplication::applicationDirPath());
    const QString dir = appDir.exists(QStringLiteral("portable.txt")) // portable mode, see main.cpp
        ? appDir.filePath(QStringLiteral("data/cache/player"))
        : QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + QStringLiteral("/player");
    const QString key = QString::fromLatin1(QCryptographicHash::hash(playerPath.toUtf8(), QCryptographicHash::Sha1).toHex());
    return dir + QLatin1Char('/') + key + QStringLiteral(".json");
}

void StreamResolver::saveCache()
{
    if (m_playerPath.isEmpty() || m_preprocessed.isEmpty() || m_signatureTimestamp <= 0)
        return;
    const QString file = cacheFile(m_playerPath);
    QDir dir = QFileInfo(file).dir();
    dir.mkpath(QStringLiteral("."));
    QSaveFile out(file); // atomic: a killed process must not leave a truncated cache behind
    if (!out.open(QIODevice::WriteOnly))
        return;
    out.write(QJsonDocument(QJsonObject{{"sts", m_signatureTimestamp}, {"preprocessed", m_preprocessed}}).toJson(QJsonDocument::Compact));
    if (!out.commit())
        return;
    // YouTube serves a few player versions side by side (the TV page names a different one on some requests), so
    // keeping only the latest would redo the slow first-time solve each time the other one comes up. Keep a few.
    constexpr int kKeepPlayers = 4;
    const QStringList cached = dir.entryList({QStringLiteral("*.json")}, QDir::Files, QDir::Time); // newest first
    for (int i = kKeepPlayers; i < cached.size(); ++i)
        dir.remove(cached.at(i));
}

void StreamResolver::solveN(const QStringList &challenges, const NSigSolver::Done &done)
{
    const bool pre = !m_preprocessed.isEmpty();
    if (!pre && m_rawSolving) {
        // The slow first-time solve (e.g. the start-up warm-up) is already running; reuse its result instead of repeating it.
        m_solveWaiters.push_back({challenges, done});
        return;
    }
    if (!pre)
        m_rawSolving = true;
    m_solver.solve(pre ? m_preprocessed : m_playerJs, pre, challenges,
                   [this, done, pre](const QHash<QString, QString> &solved, const QString &error, const QString &preprocessed) {
                       if (!pre) {
                           m_rawSolving = false;
                           const auto waiters = std::exchange(m_solveWaiters, {});
                           QTimer::singleShot(0, this, [this, waiters]() {
                               for (const auto &w : waiters)
                                   solveN(w.first, w.second);
                           });
                       }
                       if (!solved.isEmpty())
                           m_primed = true;
                       if (!pre && !preprocessed.isEmpty()) {
                           m_preprocessed = preprocessed;
                           m_playerJs.clear(); // the big script is no longer needed
                           saveCache();
                       } else if (pre && solved.isEmpty()) {
                           // A cached preprocessed player that stopped working: forget it and start over next time.
                           QFile::remove(cacheFile(m_playerPath));
                           m_preprocessed.clear();
                           m_signatureTimestamp = 0;
                           m_primed = false;
                       }
                       done(solved, error, preprocessed);
                   });
}

void StreamResolver::warmUp()
{
    if (m_busy || !m_auth || !m_auth->signedIn() || m_primed)
        return;
    withSignatureTimestamp(
        [this](int) {
            if (m_busy || m_primed || (m_preprocessed.isEmpty() && m_playerJs.isEmpty()))
                return; // a video is being resolved and will do this itself
            // First start after a player update: the full script is solved once (seconds) and cached on disk. Later
            // starts only load the cached form; solving a dummy value then makes the solver compile it now, so the
            // first video does not wait for that.
            solveN({QStringLiteral("0123456789abcdef")}, [](const QHash<QString, QString> &, const QString &, const QString &) {});
        },
        [](const QString &) {});
}

void StreamResolver::postTvPlayer(const QString &token, int signatureTimestamp)
{
    const QString videoId = m_videoId;
    static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    QString cpn;
    for (int i = 0; i < 16; ++i)
        cpn += QLatin1Char(alphabet[QRandomGenerator::global()->bounded(64)]);
    const QJsonObject extra{
        {"videoId", videoId},
        {"cpn", cpn},
        {"playbackContext", QJsonObject{
            {"contentPlaybackContext", QJsonObject{{"html5Preference", "HTML5_PREF_WANTS"},
                                                   {"lactMilliseconds", 60000},
                                                   {"isInlinePlaybackNoAd", true},
                                                   {"signatureTimestamp", signatureTimestamp}}},
            {"devicePlaybackCapabilities", QJsonObject{{"supportsVp9Encoding", true}, {"supportXhr", false}}},
        }},
    };
    {
        {
            // The regular TV client needs a PO token for its player requests; SmartTube's "downgraded" TV profile
            // (older client version, plain Cobalt user agent) does not, and still accepts the account's token.
            const QString downgradedUa = QStringLiteral("Mozilla/5.0 (DirectFB; Linux x86_64) Cobalt/4.13031-qa (unlike Gecko) Starboard/1");
            QJsonObject body = QJsonDocument::fromJson(innertube::tvRequestBody(extra)).object();
            QJsonObject context = body.value("context").toObject();
            QJsonObject client = context.value("client").toObject();
            client.insert("clientVersion", QStringLiteral("5.20260901"));
            client.insert("userAgent", downgradedUa);
            client.remove("tvAppInfo");
            context.insert("client", client);
            body.insert("context", context);
            QNetworkRequest request = innertube::tvRequest(QStringLiteral("https://www.youtube.com/youtubei/v1/player?prettyPrint=false"), token);
            request.setHeader(QNetworkRequest::UserAgentHeader, downgradedUa);
            QNetworkReply *reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
            m_reply = reply;
            connect(reply, &QNetworkReply::finished, this, [this, reply, token]() {
                if (reply != m_reply) {
                    reply->deleteLater();
                    return;
                }
                m_reply = nullptr;
                reply->deleteLater();
                if (reply->error() != QNetworkReply::NoError) {
                    m_lastError = reply->errorString();
                    qWarning().noquote() << "StreamResolver: TV client request failed:" << m_lastError;
                    attempt(0);
                    return;
                }
                const QJsonObject response = QJsonDocument::fromJson(reply->readAll()).object();
                const QJsonObject sd = response.value("streamingData").toObject();
                int urls = 0, ciphers = 0, nparam = 0;
                for (const QString &key : {QStringLiteral("formats"), QStringLiteral("adaptiveFormats")}) {
                    for (const QJsonValue &v : sd.value(key).toArray()) {
                        const QJsonObject f = v.toObject();
                        const QString url = f.value("url").toString();
                        if (!url.isEmpty()) { ++urls; if (url.contains(QLatin1String("&n=")) || url.contains(QLatin1String("?n="))) ++nparam; }
                        else if (f.contains("signatureCipher") || f.contains("cipher")) ++ciphers;
                    }
                }
                readDetails(response);
                qInfo().noquote() << "StreamResolver: response keys" << response.keys() << "videoDetails" << response.value("videoDetails").toObject().keys();
                qInfo().noquote() << "StreamResolver: TV client status"
                                  << response.value("playabilityStatus").toObject().value("status").toString()
                                  << "plain-url formats" << urls << "ciphered" << ciphers << "with n=" << nparam
                                  << "hls" << !sd.value("hlsManifestUrl").toString().isEmpty()
                                  << "reason" << response.value("playabilityStatus").toObject().value("reason").toString();
                m_live = response.value("videoDetails").toObject().value("isLive").toBool();
                m_token = token;
                if (m_live && tryHls(response))
                    return;
                const innertube::StreamChoice choice = m_live ? innertube::StreamChoice{} : innertube::chooseStreams(response, m_maxHeight, m_wantVideoItag, m_wantAudioItag, m_wantAudioLanguage, m_videoPreset);
                if (choice.ok) storeFormats(choice);
                if (!choice.ok) {
                    m_lastError = m_live ? QStringLiteral("No HLS manifest from the TV client") : choice.error;
                    attempt(0);
                    return;
                }
                const QString ua = QStringLiteral("Mozilla/5.0 (DirectFB; Linux x86_64) Cobalt/4.13031-qa (unlike Gecko) Starboard/1");
                // The URLs carry a throttling parameter "n" that the player script transforms; undecoded, googlevideo
                // answers range requests with 403.
                QStringList challenges;
                for (const QString &u : {choice.videoUrl, choice.audioUrl}) {
                    const QString n = NSigSolver::nValue(u);
                    if (!n.isEmpty() && !challenges.contains(n))
                        challenges << n;
                }
                if (challenges.isEmpty() || (m_playerJs.isEmpty() && m_preprocessed.isEmpty())) {
                    probe(choice, -1, ua);
                    return;
                }
                const QString videoId = m_videoId;
                solveN(challenges, [this, choice, ua, videoId](const QHash<QString, QString> &solved, const QString &error, const QString &) {
                    if (videoId != m_videoId || !m_busy)
                        return; // cancelled or superseded
                    if (solved.isEmpty()) {
                        m_lastError = QStringLiteral("Cannot decode the n parameter: %1").arg(error);
                        attempt(0);
                        return;
                    }
                    innertube::StreamChoice decoded = choice;
                    const auto fix = [&solved](QString &url) {
                        const QString n = NSigSolver::nValue(url);
                        if (solved.contains(n))
                            url = NSigSolver::replaceN(url, solved.value(n));
                    };
                    fix(decoded.videoUrl);
                    fix(decoded.audioUrl);
                    probe(decoded, -1, ua);
                });
            });
        }
    }
}

void StreamResolver::cancel()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    finish(false);
}

// Live streams have no fixed size, so the chunking proxy cannot serve them; mpv plays their HLS manifest itself.
bool StreamResolver::tryHls(const QJsonObject &response)
{
    const QString hls = response.value("streamingData").toObject().value("hlsManifestUrl").toString();
    if (hls.isEmpty())
        return false;
    m_proxy.clear();
    finish(false);
    emit resolved(hls, QString(), response.value("videoDetails").toObject().value("title").toString());
    return true;
}

void StreamResolver::attempt(int clientIndex)
{
    if (!m_lastError.isEmpty())
        qInfo().noquote() << "StreamResolver: previous attempt failed:" << m_lastError;
    if (clientIndex >= profiles().size()) {
        finish(false);
        emit failed(m_lastError.isEmpty() ? QStringLiteral("No client returned playable streams") : m_lastError);
        return;
    }

    const ClientProfile &p = profiles().at(clientIndex);
    QJsonObject client{{"clientName", p.name}, {"clientVersion", p.version}, {"hl", "en"}, {"gl", "US"}};
    for (auto it = p.extra.begin(); it != p.extra.end(); ++it)
        client.insert(it.key(), it.value());
    const QJsonObject body{
        {"context", QJsonObject{{"client", client}}},
        {"videoId", m_videoId},
        {"contentCheckOk", true},
        {"racyCheckOk", true},
    };

    QNetworkRequest request(QUrl(QStringLiteral("https://www.youtube.com/youtubei/v1/player?prettyPrint=false")));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(p.userAgent));
    request.setRawHeader("X-YouTube-Client-Name", QByteArray::number(p.nameId));
    request.setRawHeader("X-YouTube-Client-Version", p.version);

    QNetworkReply *reply = m_network.post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));
    m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, clientIndex]() {
        if (reply != m_reply) { // superseded
            reply->deleteLater();
            return;
        }
        m_reply = nullptr;
        reply->deleteLater();

        if (reply->error() != QNetworkReply::NoError) {
            m_lastError = reply->errorString();
            attempt(clientIndex + 1);
            return;
        }
        const QJsonObject response = QJsonDocument::fromJson(reply->readAll()).object();
        if (tryHls(response))
            return;
        const innertube::StreamChoice choice = innertube::chooseStreams(response, m_maxHeight, m_wantVideoItag, m_wantAudioItag, m_wantAudioLanguage, m_videoPreset);
        if (choice.ok) storeFormats(choice);
        if (!choice.ok) {
            m_lastError = choice.error;
            attempt(clientIndex + 1);
            return;
        }
        probe(choice, clientIndex, QString::fromLatin1(profiles().at(clientIndex).userAgent));
    });
}

// YouTube serves only the first ~1.5 MB of these URLs to anyone but refuses the rest without a proof-of-origin token
// (HTTP 403), so a response that merely parses is not proof that playback will work. Ask for a few bytes well past
// that before committing to the stream; on refusal the next client is tried and finally yt-dlp takes over.
void StreamResolver::probe(const innertube::StreamChoice &choice, int clientIndex, const QString &userAgent)
{
    constexpr qint64 kFreeLimit = 2 * 1024 * 1024; // beyond this a token is needed
    const auto commit = [this, choice, clientIndex, userAgent]() {
        // Direct URLs only accept small range requests, so mpv gets them through the loopback chunking proxy.
        m_proxy.clear();
        const QString video = choice.videoLength > 0 ? m_proxy.add(choice.videoUrl, choice.videoLength, choice.videoMime, userAgent) : QString();
        const QString audio = choice.audioLength > 0 ? m_proxy.add(choice.audioUrl, choice.audioLength, choice.audioMime, userAgent) : QString();
        if (video.isEmpty() || (!choice.audioUrl.isEmpty() && audio.isEmpty())) {
            m_lastError = QStringLiteral("Cannot proxy the stream (unknown size or no local port)");
            attempt(clientIndex + 1);
            return;
        }
        finish(false);
        emit resolved(video, audio, choice.title);
    };
    if (choice.videoLength <= kFreeLimit + 1024) { // small enough to be served whole
        commit();
        return;
    }
    const qint64 probeOffset = qMin<qint64>(4 * kFreeLimit, choice.videoLength - 1024);

    QNetworkRequest request(QUrl(choice.videoUrl + QStringLiteral("&range=%1-%2").arg(probeOffset).arg(probeOffset + 1023)));
    request.setHeader(QNetworkRequest::UserAgentHeader, userAgent);
    QNetworkReply *reply = m_network.get(request);
    m_reply = reply;
    connect(reply, &QNetworkReply::finished, this, [this, reply, clientIndex, commit]() {
        if (reply != m_reply) {
            reply->deleteLater();
            return;
        }
        m_reply = nullptr;
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            m_lastError = QStringLiteral("Stream refused beyond the first megabytes (%1); a PO token is required")
                              .arg(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt());
            attempt(clientIndex + 1);
            return;
        }
        commit();
    });
}

void StreamResolver::finish(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}
