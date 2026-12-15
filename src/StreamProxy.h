// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

class QTcpServer;
class QTcpSocket;

// googlevideo rejects open-ended and large range requests for the Android/iOS client URLs (HTTP 403); only chunks of
// a few MB are served. mpv asks for whole files, so this loopback server presents each stream as an ordinary HTTP
// resource (with Range support, so seeking works) and fetches it from YouTube chunk by chunk.
class StreamProxy : public QObject
{
    Q_OBJECT

public:
    explicit StreamProxy(QObject *parent = nullptr);

    // Registers an upstream stream and returns the loopback URL to give to mpv; empty if the server cannot listen.
    QString add(const QString &upstreamUrl, qint64 length, const QString &mimeType, const QString &userAgent);
    void clear();

private:
    struct Entry
    {
        QString url;
        qint64 length = 0;
        QString mime;
        QString userAgent;
    };
    class Session;

    void onNewConnection();

    QTcpServer *m_server;
    QNetworkAccessManager m_network;
    QHash<QString, Entry> m_entries;
    int m_nextId = 1;

    friend class Session;
};
