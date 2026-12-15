// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "AuthController.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// Name and photo of the signed-in account, for the header and the account page.
class ProfileController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AuthController *auth READ auth WRITE setAuth NOTIFY authChanged)
    Q_PROPERTY(QString name READ name NOTIFY profileChanged)
    Q_PROPERTY(QString avatarUrl READ avatarUrl NOTIFY profileChanged)

public:
    explicit ProfileController(QObject *parent = nullptr);

    AuthController *auth() const { return m_auth; }
    void setAuth(AuthController *a);
    QString name() const { return m_name; }
    QString avatarUrl() const { return m_avatarUrl; }

    Q_INVOKABLE void refresh(); // loads the profile when signed in, clears it otherwise

signals:
    void authChanged();
    void profileChanged();

private:
    QNetworkAccessManager m_network;
    AuthController *m_auth = nullptr;
    QString m_name;
    QString m_avatarUrl;
    quint64 m_generation = 0;
};
