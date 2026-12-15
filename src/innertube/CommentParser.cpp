// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "CommentParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace innertube {

namespace {

QString textOf(const QJsonValue &v)
{
    QString s = v["simpleText"].toString();
    if (s.isEmpty())
        for (const QJsonValue run : v["runs"].toArray())
            s += run["text"].toString();
    return s;
}

} // namespace

CommentsEntry parseCommentsEntry(const QByteArray &nextResponse)
{
    const QJsonDocument doc = QJsonDocument::fromJson(nextResponse);
    for (const QJsonValue panel : doc["engagementPanels"].toArray()) {
        const QJsonObject p = panel["engagementPanelSectionListRenderer"].toObject();
        if (p["panelIdentifier"].toString() != QLatin1String("comment-item-section"))
            continue;
        CommentsEntry entry;
        entry.count = textOf(p["header"]["engagementPanelTitleHeaderRenderer"]["contextualInfo"]);
        for (const QJsonValue section : p["content"]["sectionListRenderer"]["contents"].toArray()) {
            for (const QJsonValue c : section["itemSectionRenderer"]["continuations"].toArray()) {
                entry.token = c["reloadContinuationData"]["continuation"].toString();
                if (!entry.token.isEmpty())
                    return entry;
            }
        }
        return entry;
    }
    return {};
}

CommentsPage parseCommentsPage(const QByteArray &json)
{
    CommentsPage page;
    const QJsonObject section = QJsonDocument::fromJson(json)["continuationContents"]["itemSectionContinuation"].toObject();
    for (const QJsonValue item : section["contents"].toArray()) {
        const QJsonObject c = item["commentThreadRenderer"]["comment"]["commentRenderer"].toObject();
        if (c.isEmpty())
            continue;
        Comment comment;
        comment.author = textOf(c["authorText"]);
        comment.text = textOf(c["contentText"]);
        comment.published = textOf(c["publishedTimeText"]);
        comment.likes = textOf(c["voteCount"]);
        const QJsonArray avatars = c["authorThumbnail"]["thumbnails"].toArray();
        if (!avatars.isEmpty())
            comment.avatar = avatars.first()["url"].toString();
        page.comments.append(comment);
    }
    for (const QJsonValue c : section["continuations"].toArray()) {
        page.next = c["nextContinuationData"]["continuation"].toString();
        if (!page.next.isEmpty())
            break;
    }
    return page;
}

} // namespace innertube
