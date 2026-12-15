// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Layouts follow SmartTube's MediaServiceCore (GPL-3.0): common/models/gen/CommonItems.kt (LockupItem),
// common/models/V2/TileItem.java, Header.java, Metadata.java.
#include "ItemParser.h"

#include <QJsonArray>
#include <QJsonObject>

namespace innertube {

QString textOf(const QJsonValue &text)
{
    if (text.isString())
        return text.toString();
    const QString simple = text["simpleText"].toString();
    if (!simple.isEmpty())
        return simple;
    const QString content = text["content"].toString();
    if (!content.isEmpty())
        return content;
    QString joined;
    for (const QJsonValue run : text["runs"].toArray())
        joined += run["text"].toString();
    return joined;
}

namespace {

// Playlists are opened as a browse page whose id is "VL" + the playlist id.
QString browseIdForPlaylist(const QString &id)
{
    if (id.isEmpty())
        return {};
    return id.startsWith(QLatin1String("VL")) ? id : QStringLiteral("VL") + id;
}

bool parseLockup(const QJsonObject &lockup, VideoItem &item)
{
    const QString type = lockup["contentType"].toString();
    const bool playlist = type == QLatin1String("LOCKUP_CONTENT_TYPE_PLAYLIST");
    if (type != QLatin1String("LOCKUP_CONTENT_TYPE_VIDEO") && type != QLatin1String("LOCKUP_CONTENT_TYPE_SHORT") && !playlist)
        return false; // channels and others are not handled yet

    item.isShort = type == QLatin1String("LOCKUP_CONTENT_TYPE_SHORT");
    if (playlist)
        item.playlistId = browseIdForPlaylist(lockup["contentId"].toString());
    else
        item.videoId = lockup["contentId"].toString();

    const QJsonValue meta = lockup["metadata"]["lockupMetadataViewModel"];
    item.title = meta["title"]["content"].toString();

    const QJsonArray rows = meta["metadata"]["contentMetadataViewModel"]["metadataRows"].toArray();
    if (rows.size() > 0)
        item.channel = rows[0]["metadataParts"][0]["text"]["content"].toString();
    if (rows.size() > 1) {
        const QJsonArray parts = rows[1]["metadataParts"].toArray();
        if (parts.size() > 0)
            item.views = parts[0]["text"]["content"].toString();
        if (parts.size() > 1)
            item.published = parts[1]["text"]["content"].toString();
    }

    QJsonValue image = lockup["contentImage"]["thumbnailViewModel"];
    if (!image.isObject()) // playlists wrap their cover in a collection
        image = lockup["contentImage"]["collectionThumbnailViewModel"]["primaryThumbnail"]["thumbnailViewModel"];
    const QJsonArray sources = image["image"]["sources"].toArray();
    if (!sources.isEmpty())
        item.thumbnail = sources.last()["url"].toString();

    // The duration is a badge in the bottom overlay; shorts only carry a "Shorts" icon badge without text.
    for (const QJsonValue overlay : image["overlays"].toArray()) {
        for (const QJsonValue badge : overlay["thumbnailBottomOverlayViewModel"]["badges"].toArray()) {
            const QString text = badge["thumbnailBadgeViewModel"]["text"].toString();
            if (!text.isEmpty() && item.duration.isEmpty())
                item.duration = text;
        }
    }
    return (!item.videoId.isEmpty() || !item.playlistId.isEmpty()) && !item.title.isEmpty();
}

// Collects the text of the line items of one tile metadata line, skipping separators.
QStringList lineTexts(const QJsonValue &line)
{
    QStringList out;
    for (const QJsonValue entry : line["lineRenderer"]["items"].toArray()) {
        const QString t = textOf(entry["lineItemRenderer"]["text"]).trimmed();
        if (!t.isEmpty() && t != QString(QChar(0x2022))) // skip the bullet separator
            out.append(t);
    }
    return out;
}

bool parseTile(const QJsonObject &tile, VideoItem &item)
{
    QString videoId = tile["onSelectCommand"]["reelWatchEndpoint"]["videoId"].toString();
    bool reel = !videoId.isEmpty();
    if (videoId.isEmpty())
        videoId = tile["onSelectCommand"]["watchEndpoint"]["videoId"].toString();
    QString playlistId;
    if (videoId.isEmpty()) {
        // A playlist tile opens the playlist page instead of a video.
        playlistId = tile["onSelectCommand"]["browseEndpoint"]["browseId"].toString();
        if (playlistId.isEmpty())
            playlistId = tile["onSelectCommand"]["watchPlaylistEndpoint"]["playlistId"].toString();
        if (playlistId.isEmpty())
            playlistId = tile["onSelectCommand"]["watchEndpoint"]["playlistId"].toString();
        if (playlistId.isEmpty())
            return false; // neither a video nor a playlist tile
    }

    const QString contentType = tile["contentType"].toString();
    if (!contentType.isEmpty() && contentType != QLatin1String("TILE_CONTENT_TYPE_VIDEO")
        && !(playlistId.size() > 0 && contentType == QLatin1String("TILE_CONTENT_TYPE_PLAYLIST")))
        return false;

    item.videoId = videoId;
    item.playlistId = browseIdForPlaylist(playlistId);
    item.isShort = reel || tile["style"].toString() == QLatin1String("TILE_STYLE_YTLR_SHORTS");

    const QJsonValue meta = tile["metadata"]["tileMetadataRenderer"];
    item.title = textOf(meta["title"]);

    const QJsonArray lines = meta["lines"].toArray();
    if (lines.size() > 0) {
        const QStringList first = lineTexts(lines[0]);
        if (!first.isEmpty())
            item.channel = first.first();
        // The home feed puts channel, views and age on one line.
        if (lines.size() == 1 && first.size() > 1)
            item.views = first[1];
        if (lines.size() == 1 && first.size() > 2)
            item.published = first[2];
    }
    if (lines.size() > 1) {
        const QStringList second = lineTexts(lines[1]);
        if (second.size() > 0)
            item.views = second[0];
        if (second.size() > 1)
            item.published = second[1];
    }

    const QJsonValue header = tile["header"]["tileHeaderRenderer"];
    const QJsonArray thumbs = header["thumbnail"]["thumbnails"].toArray();
    if (!thumbs.isEmpty())
        item.thumbnail = thumbs.last()["url"].toString();
    for (const QJsonValue overlay : header["thumbnailOverlays"].toArray()) {
        const QString t = textOf(overlay["thumbnailOverlayTimeStatusRenderer"]["text"]);
        if (!t.isEmpty() && item.duration.isEmpty())
            item.duration = t;
        const int watched = overlay["thumbnailOverlayResumePlaybackRenderer"]["percentDurationWatched"].toInt();
        if (watched > 0)
            item.progress = watched;
    }
    return !item.title.isEmpty();
}

} // namespace

bool parseItem(const QJsonValue &entry, VideoItem &out)
{
    VideoItem item;
    bool ok = false;
    const QJsonObject lockup = entry["lockupViewModel"].toObject();
    if (!lockup.isEmpty()) {
        ok = parseLockup(lockup, item);
    } else {
        const QJsonObject tile = entry["tileRenderer"].toObject();
        if (!tile.isEmpty())
            ok = parseTile(tile, item);
    }
    if (ok)
        out = item;
    return ok;
}

} // namespace innertube
