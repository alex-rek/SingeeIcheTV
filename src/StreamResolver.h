// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantList>
#include <QVariantMap>

#include <functional>
#include <QtQml/qqmlregistration.h>

#include "AuthController.h"
#include "NSigSolver.h"
#include "StreamProxy.h"
#include "innertube/PlayerParser.h"

class QNetworkReply;

// Resolves a video id to direct stream URLs with InnerTube's /player endpoint (Android client first, then iOS),
// so playback does not need yt-dlp. Emits failed() when no client yields playable streams.
class StreamResolver : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    // Of the video being played: {title, author, views, description}, and its caption tracks [{label, lang, url}].
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)
    Q_PROPERTY(QVariantList captionTracks READ captionTracks NOTIFY detailsChanged)
    // The streams the last response offered: [{itag, label}], and the itags in use.
    Q_PROPERTY(QVariantList videoFormats READ videoFormats NOTIFY formatsChanged)
    Q_PROPERTY(QVariantList audioFormats READ audioFormats NOTIFY formatsChanged)
    // The dubs of the last response: [{id, lang, name, isDefault}], and the language code of the one in use.
    Q_PROPERTY(QVariantList audioLanguages READ audioLanguages NOTIFY formatsChanged)
    Q_PROPERTY(QString audioLanguage READ audioLanguage NOTIFY formatsChanged)
    Q_PROPERTY(int videoItag READ videoItag NOTIFY formatsChanged)
    Q_PROPERTY(int audioItag READ audioItag NOTIFY formatsChanged)
    Q_PROPERTY(AuthController *auth READ auth WRITE setAuth NOTIFY authChanged)

public:
    explicit StreamResolver(QObject *parent = nullptr);

    bool busy() const { return m_busy; }
    AuthController *auth() const { return m_auth; }
    void setAuth(AuthController *auth);

    // videoItag / audioItag pick an exact stream from videoFormats / audioFormats (0 = automatic).
    // audioLanguage (a language code such as "ru", or "") picks that dub when the video has it.
    Q_INVOKABLE void resolve(const QString &videoId, int maxHeight = 1080, int videoItag = 0, int audioItag = 0,
                             const QString &audioLanguage = QString());
    Q_INVOKABLE void cancel();
    // "Профиль видео" of the Settings ("height,fps,codec", "" = none): used by the following resolve() calls.
    Q_INVOKABLE void setVideoPreset(const QString &preset) { m_videoPreset = preset; }
    // Fetches and preprocesses the player script ahead of the first video, so playback starts sooner.
    Q_INVOKABLE void warmUp();

    QVariantMap details() const { return m_details; }
    QVariantList captionTracks() const { return m_captionTracks; }
    QVariantList videoFormats() const { return m_videoFormats; }
    QVariantList audioFormats() const { return m_audioFormats; }
    QVariantList audioLanguages() const { return m_audioLanguages; }
    QString audioLanguage() const { return m_audioLanguage; }
    int videoItag() const { return m_videoItag; }
    int audioItag() const { return m_audioItag; }

signals:
    void detailsChanged();
    void formatsChanged();
    void busyChanged();
    void authChanged();
    void resolved(const QString &videoUrl, const QString &audioUrl, const QString &title);
    void failed(const QString &message);
    void titleKnown(const QString &title); // the TV response carries no title, so it is fetched separately

private:
    void attempt(int clientIndex);
    void attemptTv();
    void withSignatureTimestamp(const std::function<void(int)> &done, const std::function<void(const QString &)> &fail);
    void solveN(const QStringList &challenges, const NSigSolver::Done &done);
    QString cacheFile(const QString &playerPath) const;
    void saveCache();
    void postTvPlayer(const QString &token, int signatureTimestamp);
    void probe(const innertube::StreamChoice &choice, int clientIndex, const QString &userAgent);
    void finish(bool busy);

    void readDetails(const QJsonObject &response);
    void fetchDetailsAnonymously(const QString &videoId);
    void storeFormats(const innertube::StreamChoice &choice);
    QVariantList m_videoFormats, m_audioFormats, m_audioLanguages;
    QString m_audioLanguage, m_wantAudioLanguage, m_videoPreset;
    int m_videoItag = 0, m_audioItag = 0;
    int m_wantVideoItag = 0, m_wantAudioItag = 0;
    QVariantMap m_details;
    QVariantList m_captionTracks;

    QNetworkAccessManager m_network;
    StreamProxy m_proxy;
    QNetworkReply *m_reply = nullptr;
    QNetworkReply *m_titleReply = nullptr;
    QString m_videoId;
    QString m_lastError;
    QString m_token;          // sign-in token of the current attempt, for the live fallbacks
    bool m_live = false;      // the video is a live stream
    bool tryHls(const QJsonObject &response); // a live stream is played from its HLS manifest
    int m_maxHeight = 1080;
    bool m_busy = false;
    AuthController *m_auth = nullptr;
    int m_signatureTimestamp = 0; // cached from the TV player script
    QString m_playerJs;           // the same script, kept for the n-parameter solver
    QString m_playerPath;         // path of that script, the cache key
    QString m_preprocessed;       // the solver's preprocessed form of it (fast to load)
    NSigSolver m_solver;
    bool m_rawSolving = false; // a slow solve on the full player script is in progress
    bool m_primed = false;     // the solver has the current player compiled, so a video's n values decode at once
    QList<QPair<QStringList, NSigSolver::Done>> m_solveWaiters;
};
