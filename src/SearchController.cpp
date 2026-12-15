// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SearchController.h"

#include "innertube/SearchParser.h"
#include "innertube/TvClient.h"

#include <QNetworkReply>

SearchController::SearchController(QObject *parent) : QObject(parent), m_model(this)
{
    connect(&m_network, &QNetworkAccessManager::finished, this, &SearchController::onFinished);
}

void SearchController::setIncludeShorts(bool on)
{
    if (m_includeShorts == on)
        return;
    m_includeShorts = on;
    applyFilter();
    emit includeShortsChanged();
}

void SearchController::search(const QString &query)
{
    const QString trimmed = query.trimmed();
    if (trimmed.isEmpty())
        return;

    if (m_reply) { // a newer search replaces the one in flight
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }

    const QNetworkRequest request = innertube::tvRequest(QStringLiteral("https://www.youtube.com/youtubei/v1/search"));
    setError({});
    setBusy(true);
    m_reply = m_network.post(request, innertube::tvRequestBody({{"query", trimmed}}));
}

void SearchController::onFinished(QNetworkReply *reply)
{
    if (reply != m_reply) { // superseded by a newer search
        reply->deleteLater();
        return;
    }
    m_reply = nullptr;
    reply->deleteLater();
    setBusy(false);

    if (reply->error() != QNetworkReply::NoError) {
        setError(reply->errorString());
        return;
    }

    QString parseError;
    const QList<VideoItem> items = innertube::parseSearchResponse(reply->readAll(), &parseError);
    if (items.isEmpty()) {
        m_allItems.clear();
        applyFilter();
        setError(parseError);
        return;
    }
    m_allItems = items;
    applyFilter();
}

void SearchController::applyFilter()
{
    if (m_includeShorts) {
        m_model.setItems(m_allItems);
        return;
    }
    QList<VideoItem> filtered;
    for (const VideoItem &item : m_allItems) {
        if (!item.isShort)
            filtered.append(item);
    }
    m_model.setItems(filtered);
}

void SearchController::setBusy(bool busy)
{
    if (m_busy == busy)
        return;
    m_busy = busy;
    emit busyChanged();
}

void SearchController::setError(const QString &error)
{
    if (m_error == error)
        return;
    m_error = error;
    emit errorChanged();
}
