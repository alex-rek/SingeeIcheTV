// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "VideoItem.h"

#include <QJsonValue>
#include <QString>

namespace innertube {

// Text of an InnerTube text object: {"simpleText": "..."}, {"runs": [{"text": "..."}]} or {"content": "..."}.
QString textOf(const QJsonValue &text);

// Parses one list entry of a TV response. Understands:
//  - {"lockupViewModel": ...}  (current format, verified on live responses)
//  - {"tileRenderer": ...}     (older format, written from SmartTube's TileItem model, not verified live)
// Returns false for entries that are not videos or shorts (playlists, channels, continuation markers, ...).
bool parseItem(const QJsonValue &entry, VideoItem &out);

} // namespace innertube
