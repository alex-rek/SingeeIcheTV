// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QNetworkRequest>

namespace innertube {

// User agent of the YouTube TV (Cobalt) client.
extern const char kTvUserAgent[];

// Request body of the TVHTML5 client: the client context plus the endpoint specific fields in `extra`
// (for example {"query": "..."} for search or {"browseId": "..."} for browse).
// clientName / clientVersion default to the TV client; the kids section uses TVHTML5_KIDS.
QByteArray tvRequestBody(const QJsonObject &extra, const QString &clientName = {}, const QString &clientVersion = {});

// Brand channel of the signed-in Google account that requests act as ("" = the account's own channel).
// Sent as X-Goog-Pageid together with the access token, like SmartTube does.
void setPageId(const QString &pageId);
// Interface language and country sent with every request (Settings → Язык/Страна), e.g. "ru" and "US".
void setLocale(const QString &language, const QString &region);

// JSON POST request to a youtubei endpoint with TV headers; adds a Bearer token when given.
QNetworkRequest tvRequest(const QString &url, const QString &accessToken = {});

} // namespace innertube
