// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Flow follows SmartTube's MediaServiceCore (GPL-3.0): auth/V2/AuthApi.java, AuthApiHelper.java.
#include "AuthController.h"

#include "innertube/AuthParser.h"
#include "innertube/TvClient.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QSettings>
#include <QUuid>

namespace {

const char kTvPageUrl[] = "https://www.youtube.com/tv";
const char kYoutubeBase[] = "https://www.youtube.com";
const char kDeviceCodeUrl[] = "https://www.youtube.com/o/oauth2/device/code";
const char kTokenUrl[] = "https://www.youtube.com/o/oauth2/token";
const char kScope[] = "http://gdata.youtube.com https://www.googleapis.com/auth/youtube-paid-content";
const char kGrantDevice[] = "http://oauth.net/grant_type/device/1.0";
const char kGrantRefresh[] = "refresh_token";

QSettings makeSettings()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope,
                     QStringLiteral("Artic Fox Apps"), QStringLiteral("SingeeIcheTV"));
}

} // namespace

AuthController::AuthController(QObject *parent) : QObject(parent)
{
    m_pollTimer.setSingleShot(true);
    connect(&m_pollTimer, &QTimer::timeout, this, &AuthController::pollToken);

    QSettings s = makeSettings();
    m_clientId = s.value(QStringLiteral("auth/clientId")).toString();
    m_clientSecret = s.value(QStringLiteral("auth/clientSecret")).toString();
    m_deviceId = s.value(QStringLiteral("auth/deviceId")).toString();
    if (m_deviceId.isEmpty()) {
        m_deviceId = QUuid::createUuid().toString(QUuid::WithoutBraces);
        saveSettings();
    }
    loadAccounts();
    if (!m_refreshToken.isEmpty() && !m_clientId.isEmpty() && !m_clientSecret.isEmpty())
        m_state = SignedIn;
}

void AuthController::loadAccounts()
{
    QSettings s = makeSettings();
    const int n = s.beginReadArray(QStringLiteral("accounts"));
    for (int i = 0; i < n; ++i) {
        s.setArrayIndex(i);
        Account a;
        a.id = s.value(QStringLiteral("id")).toString();
        a.refreshToken = s.value(QStringLiteral("refreshToken")).toString();
        a.name = s.value(QStringLiteral("name")).toString();
        a.avatarUrl = s.value(QStringLiteral("avatarUrl")).toString();
        a.pageId = s.value(QStringLiteral("pageId")).toString();
        const QJsonArray saved = QJsonDocument::fromJson(s.value(QStringLiteral("channels")).toString().toUtf8()).array();
        for (const QJsonValue v : saved)
            a.channels.append({v["name"].toString(), v["avatarUrl"].toString(), v["pageId"].toString(), false});
        if (!a.id.isEmpty() && !a.refreshToken.isEmpty())
            m_accounts.append(a);
    }
    s.endArray();
    m_activeId = s.value(QStringLiteral("auth/activeAccount")).toString();

    // Settings written before several accounts were supported hold a single token.
    const QString legacy = s.value(QStringLiteral("auth/refreshToken")).toString();
    if (m_accounts.isEmpty() && !legacy.isEmpty()) {
        Account a;
        a.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        a.refreshToken = legacy;
        m_accounts.append(a);
        m_activeId = a.id;
    }
    bool known = false;
    for (const Account &a : std::as_const(m_accounts))
        known = known || a.id == m_activeId;
    if (!known)
        m_activeId = m_accounts.isEmpty() ? QString() : m_accounts.first().id;
    for (const Account &a : std::as_const(m_accounts)) {
        if (a.id == m_activeId) {
            m_refreshToken = a.refreshToken;
            innertube::setPageId(a.pageId);
        }
    }
    if (!legacy.isEmpty() || !m_accounts.isEmpty()) {
        s.remove(QStringLiteral("auth/refreshToken"));
        saveSettings();
    }
}

QVariantList AuthController::accounts() const
{
    QVariantList list;
    for (const Account &a : m_accounts) {
        QVariantList channels;
        for (const innertube::AccountChannel &ch : a.channels) {
            channels.append(QVariantMap{{QStringLiteral("pageId"), ch.pageId},
                                        {QStringLiteral("name"), ch.name},
                                        {QStringLiteral("avatarUrl"), ch.avatarUrl},
                                        {QStringLiteral("active"), ch.pageId == a.pageId}});
        }
        list.append(QVariantMap{{QStringLiteral("id"), a.id},
                                {QStringLiteral("name"), a.name},
                                {QStringLiteral("avatarUrl"), a.avatarUrl},
                                {QStringLiteral("active"), a.id == m_activeId},
                                {QStringLiteral("channels"), channels}});
    }
    return list;
}

void AuthController::activate(const QString &accountId)
{
    for (const Account &a : std::as_const(m_accounts)) {
        if (a.id != accountId)
            continue;
        m_activeId = a.id;
        m_refreshToken = a.refreshToken;
        m_accessToken.clear();
        m_accessTokenExpires = {};
        innertube::setPageId(a.pageId);
        return;
    }
}

void AuthController::switchTo(const QString &accountId)
{
    if (accountId == m_activeId || m_state == Starting || m_state == WaitingForUser)
        return;
    activate(accountId);
    saveSettings();
    emit accountsChanged();
    emit accountSwitched();
}

void AuthController::setActiveChannels(const QList<innertube::AccountChannel> &channels)
{
    for (Account &a : m_accounts) {
        if (a.id != m_activeId)
            continue;
        a.channels = channels;
        // The channel in use is the one saved for this sign-in; if it vanished (deleted brand channel), fall back to the own one.
        const innertube::AccountChannel *current = nullptr;
        for (const innertube::AccountChannel &ch : std::as_const(a.channels))
            if (ch.pageId == a.pageId)
                current = &ch;
        if (!current) {
            a.pageId.clear();
            innertube::setPageId({});
            for (const innertube::AccountChannel &ch : std::as_const(a.channels))
                if (ch.pageId.isEmpty())
                    current = &ch;
        }
        if (current) {
            a.name = current->name;
            a.avatarUrl = current->avatarUrl;
        }
        saveSettings();
        emit accountsChanged();
        return;
    }
}

void AuthController::selectChannel(const QString &accountId, const QString &pageId)
{
    if (m_state == Starting || m_state == WaitingForUser)
        return;
    for (Account &a : m_accounts) {
        if (a.id != accountId)
            continue;
        if (accountId == m_activeId && a.pageId == pageId)
            return;
        a.pageId = pageId;
        for (const innertube::AccountChannel &ch : std::as_const(a.channels)) {
            if (ch.pageId == pageId) {
                a.name = ch.name;
                a.avatarUrl = ch.avatarUrl;
            }
        }
        activate(accountId);
        saveSettings();
        emit accountsChanged();
        emit accountSwitched();
        return;
    }
}

void AuthController::setActiveProfile(const QString &name, const QString &avatarUrl)
{
    for (Account &a : m_accounts) {
        if (a.id == m_activeId && (a.name != name || a.avatarUrl != avatarUrl)) {
            a.name = name;
            a.avatarUrl = avatarUrl;
            saveSettings();
            emit accountsChanged();
            return;
        }
    }
}

void AuthController::saveSettings()
{
    QSettings s = makeSettings();
    s.beginWriteArray(QStringLiteral("accounts"), m_accounts.size());
    for (int i = 0; i < m_accounts.size(); ++i) {
        s.setArrayIndex(i);
        s.setValue(QStringLiteral("id"), m_accounts[i].id);
        s.setValue(QStringLiteral("refreshToken"), m_accounts[i].refreshToken);
        s.setValue(QStringLiteral("name"), m_accounts[i].name);
        s.setValue(QStringLiteral("avatarUrl"), m_accounts[i].avatarUrl);
        s.setValue(QStringLiteral("pageId"), m_accounts[i].pageId);
        QJsonArray channels;
        for (const innertube::AccountChannel &ch : std::as_const(m_accounts[i].channels))
            channels.append(QJsonObject{{"name", ch.name}, {"avatarUrl", ch.avatarUrl}, {"pageId", ch.pageId}});
        s.setValue(QStringLiteral("channels"), QString::fromUtf8(QJsonDocument(channels).toJson(QJsonDocument::Compact)));
    }
    s.endArray();
    s.setValue(QStringLiteral("auth/activeAccount"), m_activeId);
    s.setValue(QStringLiteral("auth/clientId"), m_clientId);
    s.setValue(QStringLiteral("auth/clientSecret"), m_clientSecret);
    s.setValue(QStringLiteral("auth/deviceId"), m_deviceId);
    s.sync();
    // The file holds a refresh token: keep it private to the user.
    QFile::setPermissions(s.fileName(), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
}

void AuthController::setState(State s)
{
    if (m_state == s)
        return;
    m_state = s;
    emit stateChanged();
}

void AuthController::fail(const QString &message)
{
    m_pollTimer.stop();
    m_error = message;
    emit errorChanged();
    setState(Failed);
}

QNetworkReply *AuthController::postJson(const QString &url, const QByteArray &body)
{
    return m_network.post(innertube::tvRequest(url), body);
}

void AuthController::start()
{
    if (m_state == Starting || m_state == WaitingForUser)
        return;
    m_error.clear();
    emit errorChanged();
    setState(Starting);
    if (m_clientId.isEmpty() || m_clientSecret.isEmpty())
        fetchClientCredentials();
    else
        requestDeviceCode();
}

void AuthController::cancel()
{
    m_pollTimer.stop();
    if (m_state == Starting || m_state == WaitingForUser)
        setState(m_refreshToken.isEmpty() ? SignedOut : SignedIn);
}

void AuthController::signOut()
{
    m_pollTimer.stop();
    for (int i = 0; i < m_accounts.size(); ++i) {
        if (m_accounts[i].id == m_activeId) {
            m_accounts.removeAt(i);
            break;
        }
    }
    m_refreshToken.clear();
    m_accessToken.clear();
    m_accessTokenExpires = {};
    m_activeId.clear();
    innertube::setPageId({});
    if (!m_accounts.isEmpty())
        activate(m_accounts.first().id); // another saved account takes over
    saveSettings();
    emit accountsChanged();
    emit accountSwitched();
    setState(m_refreshToken.isEmpty() ? SignedOut : SignedIn);
}

void AuthController::fetchClientCredentials()
{
    QNetworkRequest page{QUrl(QString::fromLatin1(kTvPageUrl))};
    page.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(innertube::kTvUserAgent));
    page.setTransferTimeout(20000);
    QNetworkReply *reply = m_network.get(page);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (m_state != Starting)
            return;
        if (reply->error() != QNetworkReply::NoError)
            return fail(reply->errorString());

        QString path = innertube::extractBaseScriptPath(QString::fromUtf8(reply->readAll()));
        if (path.isEmpty())
            return fail(tr("Не найден скрипт YouTube TV"));
        if (path.startsWith(QLatin1Char('/')))
            path.prepend(QString::fromLatin1(kYoutubeBase));

        QNetworkRequest script{QUrl(path)};
        script.setHeader(QNetworkRequest::UserAgentHeader, QString::fromLatin1(innertube::kTvUserAgent));
        script.setTransferTimeout(60000);
        QNetworkReply *scriptReply = m_network.get(script);
        connect(scriptReply, &QNetworkReply::finished, this, [this, scriptReply]() {
            scriptReply->deleteLater();
            if (m_state != Starting)
                return;
            if (scriptReply->error() != QNetworkReply::NoError)
                return fail(scriptReply->errorString());
            if (!innertube::extractClientCredentials(QString::fromUtf8(scriptReply->readAll()), &m_clientId, &m_clientSecret))
                return fail(tr("Не удалось прочитать данные входа из скрипта YouTube TV"));
            requestDeviceCode();
        });
    });
}

void AuthController::requestDeviceCode()
{
    const QJsonObject body{
        {"client_id", m_clientId},
        {"device_id", m_deviceId},
        {"model_name", "ytlr::"},
        {"scope", QString::fromLatin1(kScope)},
    };
    QNetworkReply *reply = postJson(QString::fromLatin1(kDeviceCodeUrl), QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (m_state != Starting)
            return;
        if (reply->error() != QNetworkReply::NoError)
            return fail(reply->errorString());

        const innertube::DeviceCode code = innertube::parseDeviceCode(reply->readAll());
        if (!code.isValid())
            return fail(tr("YouTube не вернул код входа"));

        m_deviceCode = code.deviceCode;
        m_userCode = code.userCode;
        m_verificationUrl = code.verificationUrl;
        m_pollIntervalSec = qMax(code.intervalSec, 1);
        m_deviceCodeExpires = QDateTime::currentDateTime().addSecs(code.expiresInSec > 0 ? code.expiresInSec : 1800);
        emit deviceCodeChanged();
        setState(WaitingForUser);
        m_pollTimer.start(m_pollIntervalSec * 1000);
    });
}

void AuthController::pollToken()
{
    if (m_state != WaitingForUser)
        return;
    if (QDateTime::currentDateTime() > m_deviceCodeExpires)
        return fail(tr("Срок действия кода входа истёк"));

    const QJsonObject body{
        {"code", m_deviceCode},
        {"client_id", m_clientId},
        {"client_secret", m_clientSecret},
        {"grant_type", QString::fromLatin1(kGrantDevice)},
    };
    QNetworkReply *reply = postJson(QString::fromLatin1(kTokenUrl), QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        if (m_state != WaitingForUser)
            return;
        // Token endpoints answer 4xx with a JSON error while the user has not confirmed yet, so parse the body
        // even when the transport reports an HTTP error.
        const QByteArray data = reply->readAll();
        const innertube::TokenResponse token = innertube::parseTokenResponse(data);
        if (!token.refreshToken.isEmpty()) {
            Account account;
            account.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
            account.refreshToken = token.refreshToken;
            m_accounts.append(account);
            activate(account.id);
            m_accessToken = token.accessToken;
            m_accessTokenExpires = QDateTime::currentDateTime().addSecs(qMax(token.expiresInSec - 60, 0));
            saveSettings();
            emit accountsChanged();
            emit accountSwitched();
            setState(SignedIn);
            return;
        }
        // "invalid_response" covers a transient network failure; the code expiry bounds the retries.
        if (token.error == QLatin1String("authorization_pending") || token.error == QLatin1String("invalid_response")) {
            m_pollTimer.start(m_pollIntervalSec * 1000);
            return;
        }
        if (token.error == QLatin1String("slow_down")) {
            m_pollIntervalSec += 5;
            m_pollTimer.start(m_pollIntervalSec * 1000);
            return;
        }
        fail(token.error.isEmpty() ? reply->errorString() : token.error);
    });
}

void AuthController::withToken(const std::function<void(const QString &)> &ok,
                               const std::function<void(const QString &)> &failCb)
{
    if (!m_accessToken.isEmpty() && QDateTime::currentDateTime() < m_accessTokenExpires) {
        ok(m_accessToken);
        return;
    }
    if (m_refreshToken.isEmpty()) {
        failCb(tr("Вход не выполнен"));
        return;
    }
    refreshAccessToken(ok, failCb);
}

void AuthController::withTokenOrAnonymous(const std::function<void(const QString &)> &ok,
                                          const std::function<void(const QString &)> &failCb)
{
    if (m_refreshToken.isEmpty() && m_accessToken.isEmpty()) {
        ok(QString());
        return;
    }
    withToken(ok, failCb);
}

void AuthController::refreshAccessToken(const std::function<void(const QString &)> &ok,
                                        const std::function<void(const QString &)> &failCb)
{
    m_pendingOk.append(ok);
    m_pendingFail.append(failCb);
    if (m_refreshing)
        return;
    m_refreshing = true;

    const QJsonObject body{
        {"refresh_token", m_refreshToken},
        {"client_id", m_clientId},
        {"client_secret", m_clientSecret},
        {"grant_type", QString::fromLatin1(kGrantRefresh)},
    };
    QNetworkReply *reply = postJson(QString::fromLatin1(kTokenUrl), QJsonDocument(body).toJson(QJsonDocument::Compact));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_refreshing = false;
        const QList<std::function<void(const QString &)>> oks = std::move(m_pendingOk);
        const QList<std::function<void(const QString &)>> fails = std::move(m_pendingFail);
        m_pendingOk.clear();
        m_pendingFail.clear();

        const innertube::TokenResponse token = innertube::parseTokenResponse(reply->readAll());
        if (token.accessToken.isEmpty()) {
            const QString message = token.error.isEmpty() ? reply->errorString() : token.error;
            if (token.error == QLatin1String("invalid_grant")) { // refresh token revoked
                signOut();
            }
            for (const auto &f : fails)
                f(message);
            return;
        }
        m_accessToken = token.accessToken;
        m_accessTokenExpires = QDateTime::currentDateTime().addSecs(qMax(token.expiresInSec - 60, 0));
        for (const auto &f : oks)
            f(m_accessToken);
    });
}
