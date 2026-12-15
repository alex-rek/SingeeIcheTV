// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "VideoActionsController.h"

#include "innertube/TvClient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>

void VideoActionsController::setAuth(AuthController *auth)
{
    if (m_auth == auth)
        return;
    m_auth = auth;
    emit authChanged();
}

void VideoActionsController::rate(const QString &videoId, const QString &kind)
{
    static const QHash<QString, QString> messages{
        {QStringLiteral("like"), QStringLiteral("Нравится")},
        {QStringLiteral("dislike"), QStringLiteral("Не нравится")},
        {QStringLiteral("removelike"), QStringLiteral("Оценка убрана")},
    };
    if (!messages.contains(kind) || videoId.isEmpty())
        return;
    post(QStringLiteral("https://www.youtube.com/youtubei/v1/like/") + kind,
         {{"target", QJsonObject{{"videoId", videoId}}}}, messages.value(kind));
}

void VideoActionsController::addToPlaylist(const QString &playlistId, const QString &videoId)
{
    if (playlistId.isEmpty() || videoId.isEmpty())
        return;
    post(QStringLiteral("https://www.youtube.com/youtubei/v1/browse/edit_playlist"),
         {{"playlistId", playlistId},
          {"actions", QJsonArray{QJsonObject{{"action", "ACTION_ADD_VIDEO"}, {"addedVideoId", videoId}}}}},
         QStringLiteral("Добавлено в плейлист"));
}

void VideoActionsController::findChannel(const QString &videoId)
{
    if (videoId.isEmpty())
        return;
    auto send = [this, videoId](const QString &token) {
        QNetworkReply *reply = m_network.post(innertube::tvRequest(QStringLiteral("https://www.youtube.com/youtubei/v1/next"), token),
                                              innertube::tvRequestBody({{"videoId", videoId}}));
        connect(reply, &QNetworkReply::finished, this, [this, reply]() {
            reply->deleteLater();
            const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
            // The uploader sits in the metadata block under the player (SmartTube: WatchNextResult / VideoOwner).
            const QJsonArray sections = doc["contents"]["singleColumnWatchNextResults"]["results"]["results"]["contents"].toArray();
            for (const QJsonValue s : sections) {
                const QString id = s["itemSectionRenderer"]["contents"][0]["videoMetadataRenderer"]["owner"]["videoOwnerRenderer"]
                                       ["navigationEndpoint"]["browseEndpoint"]["browseId"].toString();
                if (!id.isEmpty()) {
                    emit channelFound(id);
                    return;
                }
            }
            emit failed(QStringLiteral("Канал не найден"));
        });
    };
    if (m_auth && m_auth->signedIn())
        m_auth->withToken(send, [send](const QString &) { send({}); });
    else
        send({});
}

void VideoActionsController::post(const QString &url, const QJsonObject &extra, const QString &okMessage)
{
    if (!m_auth || !m_auth->signedIn()) {
        emit failed(QStringLiteral("Войдите в аккаунт"));
        return;
    }
    m_auth->withToken(
        [this, url, extra, okMessage](const QString &token) {
            QNetworkReply *reply = m_network.post(innertube::tvRequest(url, token), innertube::tvRequestBody(extra));
            connect(reply, &QNetworkReply::finished, this, [this, reply, okMessage]() {
                reply->deleteLater();
                if (reply->error() != QNetworkReply::NoError)
                    emit failed(QStringLiteral("Не получилось: ") + reply->errorString());
                else
                    emit succeeded(okMessage);
            });
        },
        [this](const QString &message) { emit failed(message); });
}
