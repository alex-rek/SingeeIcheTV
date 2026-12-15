// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "CommunityParser.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>
#include <QUrlQuery>

namespace community {

QString hashPrefix(const QString &videoId)
{
    return QString::fromLatin1(QCryptographicHash::hash(videoId.toUtf8(), QCryptographicHash::Sha256).toHex().left(4));
}

QList<SkipSegment> parseSkipSegments(const QByteArray &json, const QString &videoId)
{
    QList<SkipSegment> result;
    const QJsonArray videos = QJsonDocument::fromJson(json).array();
    for (const QJsonValue video : videos) {
        if (video["videoID"].toString() != videoId)
            continue;
        for (const QJsonValue entry : video["segments"].toArray()) {
            const QJsonArray span = entry["segment"].toArray();
            const QString action = entry["actionType"].toString(QStringLiteral("skip"));
            if (span.size() != 2 || action != QLatin1String("skip"))
                continue;
            SkipSegment s;
            s.uuid = entry["UUID"].toString();
            s.category = entry["category"].toString();
            s.start = span[0].toDouble();
            s.end = span[1].toDouble();
            if (s.end > s.start)
                result.append(s);
        }
    }
    return result;
}

namespace {
// A crowd-sourced entry is trusted when it is locked by a moderator or has not been voted down.
bool trusted(const QJsonValue &entry)
{
    return !entry["original"].toBool() && (entry["locked"].toBool() || entry["votes"].toInt() >= 0);
}
} // namespace

Branding parseBranding(const QByteArray &json, const QString &videoId)
{
    Branding b;
    const QJsonValue video = QJsonDocument::fromJson(json).object().value(videoId);
    if (!video.isObject())
        return b;
    for (const QJsonValue t : video["titles"].toArray()) {
        if (!trusted(t))
            continue;
        QString title = t["title"].toString().trimmed();
        if (title.startsWith(QLatin1Char('>'))) // marks a title that must not be auto-formatted
            title = title.mid(1).trimmed();
        if (!title.isEmpty()) {
            b.title = title;
            break;
        }
    }
    for (const QJsonValue t : video["thumbnails"].toArray()) {
        if (!trusted(t) || !t["timestamp"].isDouble())
            continue;
        QUrl url(QStringLiteral("https://dearrow-thumb.ajay.app/api/v1/getThumbnail"));
        QUrlQuery q;
        q.addQueryItem(QStringLiteral("videoID"), videoId);
        q.addQueryItem(QStringLiteral("time"), QString::number(t["timestamp"].toDouble(), 'f', 3));
        url.setQuery(q);
        b.thumbnailUrl = url.toString();
        break;
    }
    return b;
}

} // namespace community
