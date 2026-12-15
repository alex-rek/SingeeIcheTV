// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SearchParser.h"

#include "ItemParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

namespace innertube {

namespace {

void collectItems(const QJsonArray &items, QList<VideoItem> &out)
{
    for (const QJsonValue entry : items) {
        VideoItem item;
        if (parseItem(entry, item))
            out.append(item);
    }
}

} // namespace

QList<VideoItem> parseSearchResponse(const QByteArray &json, QString *error)
{
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (doc.isNull()) {
        if (error)
            *error = QStringLiteral("Некорректный ответ: ") + parseError.errorString();
        return {};
    }

    QList<VideoItem> result;
    const QJsonArray sections = doc["contents"]["sectionListRenderer"]["contents"].toArray();
    for (const QJsonValue section : sections) {
        const QJsonValue shelf = section["shelfRenderer"]["content"];
        collectItems(shelf["horizontalListRenderer"]["items"].toArray(), result);
        collectItems(shelf["verticalListRenderer"]["items"].toArray(), result);
        collectItems(section["itemSectionRenderer"]["contents"].toArray(), result);
    }

    if (result.isEmpty() && error)
        *error = QStringLiteral("В ответе нет видео");
    return result;
}

} // namespace innertube
