// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "VideoItem.h"

#include <QByteArray>
#include <QList>
#include <QString>

namespace innertube {

struct Shelf
{
    QString title;
    QList<VideoItem> items;
    QString continuation; // loads more items into this row (home shelves)
};

struct BrowseResult
{
    QList<Shelf> shelves;
    QString continuation;        // token for the next page, empty when there is none
    bool signInRequired = false; // anonymous request: the feed only holds a sign-in prompt
    QString error;
};

// Parses a /youtubei/v1/browse response of the TVHTML5 client (home rows, subscriptions grid).
// The anonymous layout (sign-in prompt) is verified on live responses; the signed-in layout follows
// SmartTube's BrowseHelper.kt / BrowseItems.kt and is not yet verified against a live signed-in response.
BrowseResult parseBrowseResponse(const QByteArray &json);

// Parses the response of a browse request that carried a continuation token.
BrowseResult parseContinuationResponse(const QByteArray &json);

// Parses /youtubei/v1/next of the TV client: the "suggestions" shelves next to the playing video
// (contents/singleColumnWatchNextResults/pivot, as in SmartTube's next/v2/gen/WatchNextResult.kt).
BrowseResult parseWatchNextResponse(const QByteArray &json);

} // namespace innertube
