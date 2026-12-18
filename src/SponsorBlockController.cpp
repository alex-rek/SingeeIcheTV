// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SponsorBlockController.h"

#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace {
// Categories that can be acted on (the viewer picks the action per category in Settings).
const char kCategories[] = R"(["sponsor","selfpromo","interaction","intro","outro","music_offtopic","preview","filler"])";
}

QString SponsorBlockController::labelFor(const QString &category)
{
    if (category == QLatin1String("sponsor"))
        return QStringLiteral("Реклама");
    if (category == QLatin1String("selfpromo"))
        return QStringLiteral("Самореклама");
    if (category == QLatin1String("interaction"))
        return QStringLiteral("Просьба подписаться");
    if (category == QLatin1String("intro"))
        return QStringLiteral("Заставка");
    if (category == QLatin1String("outro"))
        return QStringLiteral("Концовка");
    if (category == QLatin1String("music_offtopic"))
        return QStringLiteral("Немузыкальная секция");
    if (category == QLatin1String("preview"))
        return QStringLiteral("Содержание предыдущего эпизода");
    if (category == QLatin1String("filler"))
        return QStringLiteral("Отход от темы");
    return category;
}

void SponsorBlockController::setEnabled(bool on)
{
    if (m_enabled == on)
        return;
    m_enabled = on;
    emit enabledChanged();
    if (!on) {
        m_segments.clear();
        emit segmentsChanged();
    } else if (!m_videoId.isEmpty() && m_segments.isEmpty()) {
        load(m_videoId);
    }
}

void SponsorBlockController::clear()
{
    ++m_generation;
    m_videoId.clear();
    m_lastSkipped.clear();
    m_done.clear();
    if (!m_segments.isEmpty()) {
        m_segments.clear();
        emit segmentsChanged();
    }
}

void SponsorBlockController::load(const QString &videoId)
{
    clear();
    m_videoId = videoId;
    if (!m_enabled || videoId.isEmpty())
        return;
    const quint64 generation = m_generation;
    QUrl url(QStringLiteral("https://sponsor.ajay.app/api/skipSegments/") + community::hashPrefix(videoId));
    url.setQuery(QStringLiteral("categories=") + QString::fromLatin1(QUrl::toPercentEncoding(QString::fromLatin1(kCategories)))
                 + QStringLiteral("&actionTypes=") + QString::fromLatin1(QUrl::toPercentEncoding(QStringLiteral("[\"skip\"]"))));
    QNetworkRequest request(url);
    request.setTransferTimeout(8000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, generation, videoId]() {
        reply->deleteLater();
        if (generation != m_generation || reply->error() != QNetworkReply::NoError) // 404: no segments known
            return;
        m_segments = community::parseSkipSegments(reply->readAll(), videoId);
        emit segmentsChanged();
    });
}

QVariantList SponsorBlockController::segments() const
{
    QVariantList list;
    for (const community::SkipSegment &s : m_segments)
        list.append(QVariantMap{{"start", s.start}, {"end", s.end}, {"category", s.category}});
    return list;
}

void SponsorBlockController::check(double position)
{
    if (!m_enabled || m_segments.isEmpty())
        return;
    bool inside = false;
    for (const community::SkipSegment &s : std::as_const(m_segments)) {
        const QString action = m_actions.value(s.category, QStringLiteral("notify")).toString();
        if (action == QLatin1String("none") || s.end - s.start < m_minLength)
            continue;
        if (position < s.start || position >= s.end - 0.25)
            continue;
        inside = true;
        if (s.uuid == m_lastSkipped)
            return; // already jumped over this one and the viewer came back: let them watch it
        if (m_skipOnce && m_done.contains(s.uuid))
            return;
        m_lastSkipped = s.uuid;
        m_done.insert(s.uuid);
        emit segmentEntered(labelFor(s.category), s.end, action);
        return;
    }
    if (!inside)
        m_lastSkipped.clear();
}
