// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "AuthController.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Things the signed-in viewer can do with a video: like, dislike, take the rating back, add it to a playlist.
class VideoActionsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AuthController *auth READ auth WRITE setAuth NOTIFY authChanged)

public:
    explicit VideoActionsController(QObject *parent = nullptr) : QObject(parent) {}

    AuthController *auth() const { return m_auth; }
    void setAuth(AuthController *auth);

    Q_INVOKABLE void rate(const QString &videoId, const QString &kind); // "like", "dislike" or "removelike"
    Q_INVOKABLE void findChannel(const QString &videoId); // emits channelFound() with the id of the uploader
    Q_INVOKABLE void addToPlaylist(const QString &playlistId, const QString &videoId);

signals:
    void authChanged();
    void succeeded(const QString &message);
    void failed(const QString &message);
    void channelFound(const QString &channelId);

private:
    void post(const QString &url, const QJsonObject &extra, const QString &okMessage);

    AuthController *m_auth = nullptr;
    QNetworkAccessManager m_network;
};
