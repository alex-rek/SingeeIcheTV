// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QString>

// One video tile as shown in search results and feeds.
struct VideoItem
{
    QString videoId;
    QString title;
    QString channel;
    QString views;      // "903K views"
    QString published;  // "2 months ago"
    QString duration;   // "18:38", empty for live streams
    QString thumbnail;  // URL of the largest thumbnail
    int progress = 0;   // percent of the video already watched, 0 when unknown
    bool isShort = false;
    QString playlistId; // browse id ("VL...") when the tile is a playlist; videoId is empty then
};
