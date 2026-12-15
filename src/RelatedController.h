// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "AuthController.h"
#include "VideoListModel.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// "Related videos" of the video being played: the suggestions the YouTube TV app shows next to it.
class RelatedController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AuthController *auth READ auth WRITE setAuth NOTIFY authChanged)
    Q_PROPERTY(VideoListModel *videos READ videos CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit RelatedController(QObject *parent = nullptr);

    AuthController *auth() const { return m_auth; }
    void setAuth(AuthController *a);
    VideoListModel *videos() { return &m_videos; }
    bool busy() const { return m_busy; }

    // Replaces `videos` with the suggestions for `videoId`; emits loaded() when they are in.
    Q_INVOKABLE void load(const QString &videoId);
    Q_INVOKABLE void cancel();

signals:
    void authChanged();
    void busyChanged();
    void loaded(const QString &videoId);

private:
    void post(const QString &videoId, const QString &token);
    void setBusy(bool b);

    QNetworkAccessManager m_network;
    VideoListModel m_videos;
    AuthController *m_auth = nullptr;
    bool m_busy = false;
    quint64 m_generation = 0;
};
