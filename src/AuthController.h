// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "innertube/AuthParser.h"

#include <QDateTime>
#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantList>
#include <QTimer>
#include <QtQml/qqmlregistration.h>

#include <functional>

class QNetworkReply;

// Sign-in with a device code, the same flow the YouTube TV app uses: the user opens the shown address on
// another device and types the code. SingeeIcheTV never sees the Google password.
class AuthController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(State state READ state NOTIFY stateChanged)
    Q_PROPERTY(QString userCode READ userCode NOTIFY deviceCodeChanged)
    Q_PROPERTY(QString verificationUrl READ verificationUrl NOTIFY deviceCodeChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY stateChanged)
    // Every saved account: [{id, name, avatarUrl, active}]; the token of the active one is used for all requests.
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY accountsChanged)

public:
    enum State { SignedOut, Starting, WaitingForUser, SignedIn, Failed };
    Q_ENUM(State)

    explicit AuthController(QObject *parent = nullptr);

    State state() const { return m_state; }
    bool signedIn() const { return m_state == SignedIn; }
    QString userCode() const { return m_userCode; }
    QString verificationUrl() const { return m_verificationUrl; }
    QString error() const { return m_error; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void signOut();                    // removes the active account (the next saved one becomes active)
    Q_INVOKABLE void addAccount() { start(); }     // device-code sign-in of one more account, the others stay saved
    Q_INVOKABLE void switchTo(const QString &accountId);
    // Remembers name and photo of the active account so that the list can show them without a network request.
    void setActiveProfile(const QString &name, const QString &avatarUrl);
    // Channels the active sign-in can act as (own channel + brand channels), as listed by YouTube.
    void setActiveChannels(const QList<innertube::AccountChannel> &channels);
    Q_INVOKABLE void selectChannel(const QString &accountId, const QString &pageId); // acts as that channel from now on
    QVariantList accounts() const;

    // Calls `ok` with a valid access token (refreshing it when needed) or `fail` with a message.
    void withToken(const std::function<void(const QString &)> &ok, const std::function<void(const QString &)> &fail);
    // Like withToken(), but a signed-out user gets an empty token (anonymous request) instead of a failure.
    void withTokenOrAnonymous(const std::function<void(const QString &)> &ok, const std::function<void(const QString &)> &fail);

signals:
    void stateChanged();
    void deviceCodeChanged();
    void errorChanged();
    void accountsChanged();
    void accountSwitched(); // the active account changed: everything loaded with the old one is stale

private:
    void fetchClientCredentials();
    void requestDeviceCode();
    void pollToken();
    void refreshAccessToken(const std::function<void(const QString &)> &ok,
                            const std::function<void(const QString &)> &fail);
    void saveSettings();
    void fail(const QString &message);
    void setState(State s);
    QNetworkReply *postJson(const QString &url, const QByteArray &body);

    QNetworkAccessManager m_network;
    QTimer m_pollTimer;
    State m_state = SignedOut;
    QString m_error;

    QString m_clientId;
    QString m_clientSecret;
    QString m_deviceId;
    QString m_deviceCode;
    QString m_userCode;
    QString m_verificationUrl;
    int m_pollIntervalSec = 5;
    QDateTime m_deviceCodeExpires;

    struct Account
    {
        QString id;
        QString refreshToken;
        QString name;
        QString avatarUrl;
        QString pageId;                      // brand channel in use; empty = the account's own channel
        QList<innertube::AccountChannel> channels;
    };
    QList<Account> m_accounts;
    QString m_activeId;
    void activate(const QString &accountId);
    void loadAccounts();

    QString m_refreshToken;
    QString m_accessToken;
    QDateTime m_accessTokenExpires;
    bool m_refreshing = false;
    QList<std::function<void(const QString &)>> m_pendingOk;
    QList<std::function<void(const QString &)>> m_pendingFail;
};
