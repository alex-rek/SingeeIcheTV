// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "VideoItem.h"

#include <QByteArray>
#include <QList>

namespace innertube {

// Parses a /youtubei/v1/search response made with the TVHTML5 client.
// Items arrive as `lockupViewModel` (the older `tileRenderer` is not used by the TV client any more).
// Returns an empty list when the JSON is invalid or has no video items.
QList<VideoItem> parseSearchResponse(const QByteArray &json, QString *error = nullptr);

} // namespace innertube
