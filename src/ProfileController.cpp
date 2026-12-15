// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "ProfileController.h"

#include "innertube/AuthParser.h"
#include "innertube/TvClient.h"

#include <QFile>
#include <QNetworkReply>

ProfileController::ProfileController(QObject *parent) : QObject(parent) {}

void ProfileController::setAuth(AuthController *a)
{
    if (m_auth == a)
        return;
    m_auth = a;
    emit authChanged();
}

void ProfileController::refresh()
{
    const quint64 generation = ++m_generation;
    if (m_auth && m_auth->signedIn()) {
        // Show what is known about the active account right away; the request below refreshes it.
        QString name, avatar;
        for (const QVariant &v : m_auth->accounts()) {
            const QVariantMap a = v.toMap();
            if (a.value(QStringLiteral("active")).toBool()) {
                name = a.value(QStringLiteral("name")).toString();
                avatar = a.value(QStringLiteral("avatarUrl")).toString();
            }
        }
        if (name != m_name || avatar != m_avatarUrl) {
            m_name = name;
            m_avatarUrl = avatar;
            emit profileChanged();
        }
    }
    if (!m_auth || !m_auth->signedIn()) {
        if (!m_name.isEmpty() || !m_avatarUrl.isEmpty()) {
            m_name.clear();
            m_avatarUrl.clear();
            emit profileChanged();
        }
        return;
    }
    m_auth->withToken(
        [this, generation](const QString &token) {
            if (generation != m_generation)
                return;
            QNetworkReply *reply = m_network.post(
                innertube::tvRequest(QStringLiteral("https://www.youtube.com/youtubei/v1/account/accounts_list"), token),
                innertube::tvRequestBody({{"accountReadMask", QJsonObject{{"returnOwner", true}, {"returnBrandAccounts", true}, {"returnPersonaAccounts", false}}}}));
            connect(reply, &QNetworkReply::finished, this, [this, reply, generation]() {
                reply->deleteLater();
                if (generation != m_generation)
                    return;
                const QByteArray data = reply->readAll();
                if (qEnvironmentVariableIsSet("SINGEEICHETV_DUMP_FEEDS")) {
                    QFile dump(QStringLiteral("/tmp/singeeichetv_accounts.json"));
                    if (dump.open(QIODevice::WriteOnly))
                        dump.write(data);
                }
                const QList<innertube::AccountChannel> channels = innertube::parseAccountChannels(data);
                if (!channels.isEmpty() && m_auth) {
                    m_auth->setActiveChannels(channels); // also picks the channel in use and updates name and photo
                    for (const QVariant &v : m_auth->accounts()) {
                        const QVariantMap a = v.toMap();
                        if (!a.value(QStringLiteral("active")).toBool())
                            continue;
                        const QString name = a.value(QStringLiteral("name")).toString();
                        const QString avatar = a.value(QStringLiteral("avatarUrl")).toString();
                        if (name != m_name || avatar != m_avatarUrl) {
                            m_name = name;
                            m_avatarUrl = avatar;
                            emit profileChanged();
                        }
                    }
                    return;
                }
                const innertube::AccountProfile profile = innertube::parseAccountProfile(data);
                if (profile.isValid()) {
                    const bool changed = profile.name != m_name || profile.avatarUrl != m_avatarUrl;
                    m_name = profile.name;
                    m_avatarUrl = profile.avatarUrl;
                    if (m_auth)
                        m_auth->setActiveProfile(m_name, m_avatarUrl);
                    if (changed)
                        emit profileChanged();
                }
            });
        },
        [](const QString &) {});
}
