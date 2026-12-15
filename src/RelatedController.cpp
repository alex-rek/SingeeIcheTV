// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "RelatedController.h"

#include "innertube/BrowseParser.h"
#include "innertube/TvClient.h"

#include <QFile>
#include <QNetworkReply>

RelatedController::RelatedController(QObject *parent) : QObject(parent), m_videos(this) {}

void RelatedController::setAuth(AuthController *a)
{
    if (m_auth == a)
        return;
    m_auth = a;
    emit authChanged();
}

void RelatedController::setBusy(bool b)
{
    if (m_busy == b)
        return;
    m_busy = b;
    emit busyChanged();
}

void RelatedController::cancel()
{
    ++m_generation;
    setBusy(false);
}

void RelatedController::load(const QString &videoId)
{
    const quint64 generation = ++m_generation;
    m_videos.setItems({});
    setBusy(true);
    if (m_auth && m_auth->signedIn()) {
        m_auth->withToken(
            [this, videoId, generation](const QString &token) {
                if (generation == m_generation)
                    post(videoId, token);
            },
            [this, videoId, generation](const QString &) {
                if (generation == m_generation)
                    post(videoId, {}); // suggestions also work without an account
            });
    } else {
        post(videoId, {});
    }
}

void RelatedController::post(const QString &videoId, const QString &token)
{
    const quint64 generation = m_generation;
    QNetworkReply *reply = m_network.post(
        innertube::tvRequest(QStringLiteral("https://www.youtube.com/youtubei/v1/next"), token),
        innertube::tvRequestBody({{"videoId", videoId}}));
    connect(reply, &QNetworkReply::finished, this, [this, reply, videoId, generation]() {
        reply->deleteLater();
        if (generation != m_generation)
            return;
        setBusy(false);
        const QByteArray data = reply->readAll();
        if (qEnvironmentVariableIsSet("SINGEEICHETV_DUMP_FEEDS")) {
            QFile dump(QStringLiteral("/tmp/singeeichetv_related.json"));
            if (dump.open(QIODevice::WriteOnly))
                dump.write(data);
        }
        const innertube::BrowseResult result = innertube::parseWatchNextResponse(data);
        QList<VideoItem> items;
        for (const innertube::Shelf &shelf : result.shelves) {
            for (const VideoItem &item : shelf.items) {
                if (!item.videoId.isEmpty() && item.videoId != videoId)
                    items.append(item);
            }
        }
        m_videos.setItems(items);
        emit loaded(videoId);
    });
}
