// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace innertube {

struct DeviceCode
{
    QString deviceCode;
    QString userCode;        // shown to the user, entered at verificationUrl
    QString verificationUrl; // e.g. https://www.google.com/device
    int intervalSec = 5;
    int expiresInSec = 0;
    bool isValid() const { return !deviceCode.isEmpty() && !userCode.isEmpty(); }
};

struct TokenResponse
{
    QString accessToken;
    QString refreshToken;
    int expiresInSec = 0;
    QString error; // "authorization_pending", "slow_down", "expired_token", "access_denied", ...
};

struct AccountProfile
{
    QString name;
    QString avatarUrl; // largest photo
    bool isValid() const { return !name.isEmpty() || !avatarUrl.isEmpty(); }
};

// One channel of the signed-in Google account: its own channel plus its brand channels.
struct AccountChannel
{
    QString name;
    QString avatarUrl;
    QString pageId;   // empty for the account's own channel
    bool selected = false;
};

// All channels listed by accounts_list (request it with returnBrandAccounts).
QList<AccountChannel> parseAccountChannels(const QByteArray &json);

// Reads the account that is signed in from /youtubei/v1/account/accounts_list (the selected one, else the first).
AccountProfile parseAccountProfile(const QByteArray &json);

// Path of the YouTube TV base script found in https://www.youtube.com/tv (three known layouts).
QString extractBaseScriptPath(const QString &tvHtml);

// The public OAuth client of the YouTube TV app, embedded in its base script.
bool extractClientCredentials(const QString &script, QString *clientId, QString *clientSecret);

DeviceCode parseDeviceCode(const QByteArray &json);
TokenResponse parseTokenResponse(const QByteArray &json);

} // namespace innertube
