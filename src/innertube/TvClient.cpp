// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Client values follow SmartTube's MediaServiceCore (GPL-3.0): innertube/utils/Constants.kt (CLIENTS.TV) and
// common/helpers/AppClient.kt. The client version changes often and may need updating.
#include "TvClient.h"

#include <QJsonDocument>
#include <QUrl>

namespace innertube {

const char kTvUserAgent[] =
    "Mozilla/5.0 (ChromiumStylePlatform) Cobalt/25.lts.30.1034943-gold (unlike Gecko), "
    "Unknown_TV_Unknown_0/Unknown (Unknown, Unknown)";

namespace {
const char kTvClientVersion[] = "7.20260901.15.00";
}

namespace {
QString g_pageId;
}

void setPageId(const QString &pageId)
{
    g_pageId = pageId;
}

static QString g_language = QStringLiteral("ru");
static QString g_region = QStringLiteral("US");

void setLocale(const QString &language, const QString &region)
{
    g_language = language.isEmpty() ? QStringLiteral("ru") : language;
    g_region = region.isEmpty() ? QStringLiteral("US") : region;
}

QByteArray tvRequestBody(const QJsonObject &extra, const QString &clientName, const QString &clientVersion)
{
    const QJsonObject client{
        {"clientName", clientName.isEmpty() ? QStringLiteral("TVHTML5") : clientName},
        {"clientVersion", clientVersion.isEmpty() ? QString::fromLatin1(kTvClientVersion) : clientVersion},
        {"clientScreen", "WATCH"},
        {"userAgent", kTvUserAgent},
        {"tvAppInfo", QJsonObject{{"appQuality", "TV_APP_QUALITY_FULL_ANIMATION"}, {"zylonLeftNav", true}}},
        {"webpSupport", false},
        {"animatedWebpSupport", true},
        {"acceptLanguage", g_language},
        {"acceptRegion", g_region},
        {"utcOffsetMinutes", "0"},
    };
    QJsonObject body{
        {"context", QJsonObject{
            {"client", client},
            {"user", QJsonObject{{"enableSafetyMode", false}, {"lockedSafetyMode", false}}},
        }},
        {"racyCheckOk", true},
        {"contentCheckOk", true},
    };
    for (auto it = extra.begin(); it != extra.end(); ++it)
        body.insert(it.key(), it.value());
    return QJsonDocument(body).toJson(QJsonDocument::Compact);
}

QNetworkRequest tvRequest(const QString &url, const QString &accessToken)
{
    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(kTvUserAgent));
    request.setRawHeader("Referer", "https://www.youtube.com/tv");
    if (!accessToken.isEmpty())
    {
        request.setRawHeader("Authorization", "Bearer " + accessToken.toUtf8());
        if (!g_pageId.isEmpty())
            request.setRawHeader("X-Goog-Pageid", g_pageId.toUtf8());
    }
    request.setTransferTimeout(20000);
    return request;
}

} // namespace innertube
