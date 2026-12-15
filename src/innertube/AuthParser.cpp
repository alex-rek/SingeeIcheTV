// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Patterns follow SmartTube's MediaServiceCore (GPL-3.0): app/models/AppInfo.java and ClientData.java.
#include "AuthParser.h"

#include "ItemParser.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace innertube {

QString extractBaseScriptPath(const QString &tvHtml)
{
    static const QRegularExpression patterns[] = {
        QRegularExpression(QStringLiteral("id=\"base-js\" src=\"(.*?)\"")),
        QRegularExpression(QStringLiteral("\\.src = '(.*?m=base)'")),       // Cobalt layout
        QRegularExpression(QStringLiteral("\\.src = '(.*?)'; .\\.id = 'base-js'")), // newer Cobalt layout
    };
    for (const QRegularExpression &re : patterns) {
        const QRegularExpressionMatch m = re.match(tvHtml);
        if (m.hasMatch())
            return m.captured(1);
    }
    return {};
}

bool extractClientCredentials(const QString &script, QString *clientId, QString *clientSecret)
{
    static const QRegularExpression re(
        QStringLiteral("clientId:\"([-\\w]+\\.apps\\.googleusercontent\\.com)\",\\n?[$\\w]+:\"(\\w+)\""));
    const QRegularExpressionMatch m = re.match(script);
    if (!m.hasMatch())
        return false;
    if (clientId)
        *clientId = m.captured(1);
    if (clientSecret)
        *clientSecret = m.captured(2);
    return true;
}

DeviceCode parseDeviceCode(const QByteArray &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    DeviceCode code;
    code.deviceCode = o["device_code"].toString();
    code.userCode = o["user_code"].toString();
    code.verificationUrl = o["verification_url"].toString(QStringLiteral("https://www.google.com/device"));
    code.intervalSec = o["interval"].toInt(5);
    code.expiresInSec = o["expires_in"].toInt();
    return code;
}

TokenResponse parseTokenResponse(const QByteArray &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    TokenResponse t;
    t.accessToken = o["access_token"].toString();
    t.refreshToken = o["refresh_token"].toString();
    t.expiresInSec = o["expires_in"].toInt();
    t.error = o["error"].toString();
    if (o.isEmpty())
        t.error = QStringLiteral("invalid_response");
    return t;
}

AccountProfile parseAccountProfile(const QByteArray &json)
{
    AccountProfile profile;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    const QJsonArray items =
        doc["contents"][0]["accountSectionListRenderer"]["contents"][0]["accountItemSectionRenderer"]["contents"].toArray();
    QJsonValue chosen;
    for (const QJsonValue entry : items) {
        const QJsonValue account = entry["accountItem"];
        if (!account.isObject())
            continue;
        if (chosen.isUndefined() || account["isSelected"].toBool()) {
            chosen = account;
            if (account["isSelected"].toBool())
                break;
        }
    }
    if (chosen.isUndefined())
        return profile;
    profile.name = textOf(chosen["accountName"]);
    const QJsonArray photos = chosen["accountPhoto"]["thumbnails"].toArray();
    if (!photos.isEmpty())
        profile.avatarUrl = photos.last()["url"].toString();
    return profile;
}

QList<AccountChannel> parseAccountChannels(const QByteArray &json)
{
    QList<AccountChannel> channels;
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    const QJsonArray items =
        doc["contents"][0]["accountSectionListRenderer"]["contents"][0]["accountItemSectionRenderer"]["contents"].toArray();
    for (const QJsonValue entry : items) {
        const QJsonValue account = entry["accountItem"];
        if (!account.isObject() || account["isDisabled"].toBool())
            continue;
        AccountChannel ch;
        ch.name = textOf(account["accountName"]);
        const QJsonArray photos = account["accountPhoto"]["thumbnails"].toArray();
        if (!photos.isEmpty())
            ch.avatarUrl = photos.last()["url"].toString();
        for (const QJsonValue token : account["serviceEndpoint"]["selectActiveIdentityEndpoint"]["supportedTokens"].toArray()) {
            const QString pageId = token["pageIdToken"]["pageId"].toString();
            if (!pageId.isEmpty()) {
                ch.pageId = pageId;
                break;
            }
        }
        ch.selected = account["isSelected"].toBool();
        channels.append(ch);
    }
    return channels;
}

} // namespace innertube
