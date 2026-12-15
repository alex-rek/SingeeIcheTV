// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "AuthController.h"
#include "innertube/CommentParser.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// Comments of the video being played, paged: load(videoId) finds the comments section of /next and fetches the
// first page, loadMore() the following ones.
class CommentsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(AuthController *auth READ auth WRITE setAuth NOTIFY authChanged)
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(QString total READ total NOTIFY itemsChanged)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY itemsChanged)
    Q_PROPERTY(QString error READ error NOTIFY itemsChanged)

public:
    explicit CommentsController(QObject *parent = nullptr);

    AuthController *auth() const { return m_auth; }
    void setAuth(AuthController *a);
    QVariantList items() const { return m_items; }
    QString total() const { return m_total; }
    bool busy() const { return m_busy; }
    bool hasMore() const { return !m_next.isEmpty(); }
    QString error() const { return m_error; }

    Q_INVOKABLE void load(const QString &videoId);
    Q_INVOKABLE void loadMore();
    Q_INVOKABLE void cancel();

signals:
    void authChanged();
    void itemsChanged();
    void busyChanged();

private:
    void post(const QJsonObject &extra, bool entry);
    void send(const QJsonObject &extra, bool entry, const QString &token, quint64 generation);
    void setBusy(bool b);

    QNetworkAccessManager m_network;
    AuthController *m_auth = nullptr;
    QVariantList m_items;
    QString m_total;
    QString m_next;
    QString m_error;
    bool m_busy = false;
    quint64 m_generation = 0;
};
