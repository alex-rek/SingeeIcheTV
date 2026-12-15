// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "DeArrow.h"

#include <QCoreApplication>
#include <QImageReader>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>

namespace {
constexpr int kMaxParallel = 6;
}

DeArrow *DeArrow::instance()
{
    static DeArrow *self = new DeArrow;
    return self;
}

DeArrow::DeArrow() : QObject(QCoreApplication::instance())
{
    m_enabled = storedEnabled();
}

bool DeArrow::storedEnabled()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Artic Fox Apps"),
                     QStringLiteral("SingeeIcheTV"))
        .value(QStringLiteral("settings/deArrow"), true)
        .toBool();
}

void DeArrow::setEnabled(bool on)
{
    m_enabled = on;
}

bool DeArrow::cached(const QString &videoId, community::Branding *out) const
{
    const auto it = m_cache.constFind(videoId);
    if (it == m_cache.constEnd())
        return false;
    *out = it.value();
    return true;
}

void DeArrow::request(const QString &videoId)
{
    if (!m_enabled || videoId.isEmpty() || m_cache.contains(videoId) || m_inFlight.contains(videoId))
        return;
    m_inFlight.insert(videoId);
    m_queue.enqueue(videoId);
    pump();
}

void DeArrow::pump()
{
    while (m_active < kMaxParallel && !m_queue.isEmpty()) {
        const QString videoId = m_queue.dequeue();
        ++m_active;
        QNetworkRequest request(QUrl(QStringLiteral("https://sponsor.ajay.app/api/branding/") + community::hashPrefix(videoId)));
        request.setTransferTimeout(8000);
        QNetworkReply *reply = m_network.get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, videoId]() {
            reply->deleteLater();
            --m_active;
            m_inFlight.remove(videoId);
            // 404 means nobody has branded this prefix; a transport error is not cached so a later list can retry.
            const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (reply->error() == QNetworkReply::NoError || status == 404) {
                community::Branding b = reply->error() == QNetworkReply::NoError
                    ? community::parseBranding(reply->readAll(), videoId)
                    : community::Branding();
                // The thumbnail service answers with WebP; without the Qt WebP plugin keep YouTube's own picture.
                static const bool webp = QImageReader::supportedImageFormats().contains("webp");
                if (!webp)
                    b.thumbnailUrl.clear();
                m_cache.insert(videoId, b);
                if (m_enabled && (!b.title.isEmpty() || !b.thumbnailUrl.isEmpty()))
                    emit branded(videoId, b.title, b.thumbnailUrl);
            }
            pump();
        });
    }
}
