// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Layout follows SmartTube's MediaServiceCore (GPL-3.0): browse/v2/gen/BrowseHelper.kt
// (getShelves, getItems, getTabs, getContinuationToken).
#include "BrowseParser.h"

#include "ItemParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace innertube {

namespace {

QString continuationTokenOf(const QJsonValue &entry)
{
    return entry["continuationItemRenderer"]["continuationEndpoint"]["continuationCommand"]["token"].toString();
}

// Adds the videos of `items` to `shelf` and returns a continuation token found among them.
QString collectItems(const QJsonArray &items, Shelf &shelf)
{
    QString token;
    for (const QJsonValue entry : items) {
        VideoItem item;
        if (parseItem(entry, item)) {
            shelf.items.append(item);
            continue;
        }
        const QString t = continuationTokenOf(entry);
        if (!t.isEmpty())
            token = t;
    }
    return token;
}

QString shelfTitle(const QJsonValue &shelfRenderer)
{
    QString title = textOf(shelfRenderer["headerRenderer"]["shelfHeaderRenderer"]["title"]);
    if (title.isEmpty())
        title = textOf(shelfRenderer["headerRenderer"]["shelfHeaderRenderer"]["avatarLockup"]["avatarLockupRenderer"]["title"]);
    return title;
}

// The surface holding the feed: either directly in the browse renderer or in the first tab of the
// secondary navigation (subscriptions: "All" tab).
QJsonValue findSurface(const QJsonDocument &doc)
{
    const QJsonValue content = doc["contents"]["tvBrowseRenderer"]["content"];
    QJsonValue surface = content["tvSurfaceContentRenderer"]["content"];
    if (!surface.isUndefined() && !surface.isNull())
        return surface;

    const QJsonArray sections = content["tvSecondaryNavRenderer"]["sections"].toArray();
    for (const QJsonValue section : sections) {
        const QJsonArray tabs = section["tvSecondaryNavSectionRenderer"]["tabs"].toArray();
        for (const QJsonValue tab : tabs) {
            QJsonValue tabContent = tab["tabRenderer"]["content"]["tvSurfaceContentRenderer"]["content"];
            if (tabContent.isUndefined() || tabContent.isNull())
                tabContent = tab["expandableTabRenderer"]["content"]["tvSurfaceContentRenderer"]["content"];
            if (!tabContent.isUndefined() && !tabContent.isNull())
                return tabContent;
        }
    }
    return {};
}

} // namespace

BrowseResult parseBrowseResponse(const QByteArray &json)
{
    BrowseResult result;
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (doc.isNull()) {
        result.error = QStringLiteral("Некорректный ответ: ") + parseError.errorString();
        return result;
    }
    if (doc["error"].isObject()) {
        result.error = doc["error"]["message"].toString(QStringLiteral("Запрос не выполнен"));
        return result;
    }

    const QJsonValue surface = findSurface(doc);

    // Home: rows of shelves.
    for (const QJsonValue section : surface["sectionListRenderer"]["contents"].toArray()) {
        const QJsonValue shelfRenderer = section["shelfRenderer"];
        if (shelfRenderer.isObject()) {
            Shelf shelf;
            shelf.title = shelfTitle(shelfRenderer);
            const QJsonValue content = shelfRenderer["content"];
            collectItems(content["horizontalListRenderer"]["items"].toArray(), shelf);
            collectItems(content["gridRenderer"]["items"].toArray(), shelf);
            shelf.continuation = content["horizontalListRenderer"]["continuations"][0]["nextContinuationData"]["continuation"].toString();
            if (!shelf.items.isEmpty())
                result.shelves.append(shelf);
        } else if (section["gridRenderer"].isObject()) {
            Shelf shelf;
            shelf.title = textOf(section["gridRenderer"]["header"]["gridHeaderRenderer"]["title"]);
            const QString token = collectItems(section["gridRenderer"]["items"].toArray(), shelf);
            if (!token.isEmpty())
                result.continuation = token;
            if (!shelf.items.isEmpty())
                result.shelves.append(shelf);
        }
    }

    // More rows of the home feed.
    const QString sectionToken = surface["sectionListRenderer"]["continuations"][0]["nextContinuationData"]["continuation"].toString();
    if (!sectionToken.isEmpty())
        result.continuation = sectionToken;

    // Subscriptions: one grid.
    const QJsonValue grid = surface["gridRenderer"];
    if (grid.isObject()) {
        Shelf shelf;
        const QString token = collectItems(grid["items"].toArray(), shelf);
        result.continuation = token.isEmpty()
            ? grid["continuations"][0]["nextContinuationData"]["continuation"].toString()
            : token;
        if (!shelf.items.isEmpty())
            result.shelves.append(shelf);
    }

    // A playlist page (also Watch later and Liked videos): the videos sit in the right column of a two-column layout.
    const QJsonValue list = surface["twoColumnRenderer"]["rightColumn"]["playlistVideoListRenderer"];
    if (list.isObject()) {
        Shelf shelf;
        const QString token = collectItems(list["contents"].toArray(), shelf);
        result.continuation = token.isEmpty()
            ? list["continuations"][0]["nextContinuationData"]["continuation"].toString()
            : token;
        if (!shelf.items.isEmpty())
            result.shelves.append(shelf);
    }

    if (result.shelves.isEmpty()) {
        // Anonymous requests answer with a sign-in nudge or promo instead of videos.
        result.signInRequired = json.contains("feedNudgeRenderer") || json.contains("genericPromoRenderer");
        result.error = result.signInRequired ? QStringLiteral("Войдите, чтобы увидеть эту ленту")
                                             : QStringLiteral("Лента пуста или имеет неизвестный формат");
    }
    return result;
}

BrowseResult parseContinuationResponse(const QByteArray &json)
{
    BrowseResult result;
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (doc.isNull()) {
        result.error = QStringLiteral("Некорректный ответ: ") + parseError.errorString();
        return result;
    }

    Shelf shelf;
    QString token;
    for (const QJsonValue action : doc["onResponseReceivedActions"].toArray()) {
        QJsonArray items = action["appendContinuationItemsAction"]["continuationItems"].toArray();
        if (items.isEmpty())
            items = action["reloadContinuationItemsCommand"]["continuationItems"].toArray();
        const QString t = collectItems(items, shelf);
        if (!t.isEmpty())
            token = t;
    }
    // Older shape.
    const QJsonValue gridCont = doc["continuationContents"]["gridContinuation"];
    if (gridCont.isObject()) {
        const QString t = collectItems(gridCont["items"].toArray(), shelf);
        token = t.isEmpty() ? gridCont["continuations"][0]["nextContinuationData"]["continuation"].toString() : t;
    }
    const QJsonValue listCont = doc["continuationContents"]["playlistVideoListContinuation"];
    if (listCont.isObject()) {
        const QString t = collectItems(listCont["contents"].toArray(), shelf);
        token = t.isEmpty() ? listCont["continuations"][0]["nextContinuationData"]["continuation"].toString() : t;
    }

    // More items of one home row.
    const QJsonValue rowCont = doc["continuationContents"]["horizontalListContinuation"];
    if (rowCont.isObject()) {
        collectItems(rowCont["items"].toArray(), shelf);
        token = rowCont["continuations"][0]["nextContinuationData"]["continuation"].toString();
    }
    // More rows of the home feed.
    const QJsonValue sectionCont = doc["continuationContents"]["sectionListContinuation"];
    if (sectionCont.isObject()) {
        for (const QJsonValue section : sectionCont["contents"].toArray()) {
            const QJsonValue shelfRenderer = section["shelfRenderer"];
            if (!shelfRenderer.isObject())
                continue;
            Shelf row;
            row.title = shelfTitle(shelfRenderer);
            collectItems(shelfRenderer["content"]["horizontalListRenderer"]["items"].toArray(), row);
            collectItems(shelfRenderer["content"]["gridRenderer"]["items"].toArray(), row);
            row.continuation = shelfRenderer["content"]["horizontalListRenderer"]["continuations"][0]["nextContinuationData"]["continuation"].toString();
            if (!row.items.isEmpty())
                result.shelves.append(row);
        }
        token = sectionCont["continuations"][0]["nextContinuationData"]["continuation"].toString();
        result.continuation = token;
        return result;
    }

    if (!shelf.items.isEmpty())
        result.shelves.append(shelf);
    result.continuation = token;
    return result;
}

BrowseResult parseWatchNextResponse(const QByteArray &json)
{
    BrowseResult result;
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
    if (doc.isNull()) {
        result.error = QStringLiteral("Некорректный ответ: ") + parseError.errorString();
        return result;
    }
    if (doc["error"].isObject()) {
        result.error = doc["error"]["message"].toString(QStringLiteral("Запрос не выполнен"));
        return result;
    }
    const QJsonValue pivot = doc["contents"]["singleColumnWatchNextResults"]["pivot"];
    QJsonArray sections = pivot["sectionListRenderer"]["contents"].toArray();
    if (sections.isEmpty())
        sections = pivot["pivot"]["contents"].toArray();
    for (const QJsonValue section : sections) {
        const QJsonValue shelfRenderer = section["shelfRenderer"];
        Shelf shelf;
        shelf.title = shelfTitle(shelfRenderer);
        const QJsonValue content = shelfRenderer["content"];
        collectItems(content["horizontalListRenderer"]["items"].toArray(), shelf);
        collectItems(content["gridRenderer"]["items"].toArray(), shelf);
        if (!shelf.items.isEmpty())
            result.shelves.append(shelf);
    }
    if (result.shelves.isEmpty())
        result.error = QStringLiteral("Похожих видео нет");
    return result;
}

} // namespace innertube
