// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "StreamProxy.h"

#include <QDebug>
#include <QHostAddress>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTcpSocket>

namespace {
constexpr qint64 kChunkSize = 6 * 1024 * 1024;
}

// One client connection: parses the request, then streams the requested byte range chunk by chunk.
class StreamProxy::Session : public QObject
{
public:
    Session(StreamProxy *proxy, QTcpSocket *socket) : QObject(socket), m_proxy(proxy), m_socket(socket)
    {
        connect(socket, &QTcpSocket::readyRead, this, &Session::onReadyRead);
        connect(socket, &QTcpSocket::disconnected, this, [this]() { abortUpstream(); m_socket->deleteLater(); });
    }

private:
    void onReadyRead()
    {
        if (m_started)
            return;
        m_request += m_socket->readAll();
        const int end = m_request.indexOf("\r\n\r\n");
        if (end < 0) {
            if (m_request.size() > 16384)
                respondError(431, "Request Header Fields Too Large");
            return;
        }
        m_started = true;
        handle(QString::fromLatin1(m_request.left(end)));
    }

    void handle(const QString &head)
    {
        const QStringList lines = head.split(QStringLiteral("\r\n"));
        const QStringList request = lines.value(0).split(' ');
        if (request.size() < 2 || (request[0] != QLatin1String("GET") && request[0] != QLatin1String("HEAD"))) {
            respondError(405, "Method Not Allowed");
            return;
        }
        const auto it = m_proxy->m_entries.constFind(request[1].mid(1));
        if (it == m_proxy->m_entries.constEnd()) {
            respondError(404, "Not Found");
            return;
        }
        m_entry = *it;
        const bool headOnly = request[0] == QLatin1String("HEAD");

        qint64 start = 0, last = m_entry.length - 1;
        bool partial = false;
        static const QRegularExpression rangeRe(QStringLiteral("^bytes=(\\d*)-(\\d*)$"));
        for (const QString &line : lines) {
            if (!line.startsWith(QLatin1String("Range:"), Qt::CaseInsensitive))
                continue;
            const auto m = rangeRe.match(line.mid(6).trimmed());
            if (!m.hasMatch())
                continue;
            partial = true;
            if (m.captured(1).isEmpty()) { // suffix range: the last N bytes
                start = qMax<qint64>(0, m_entry.length - m.captured(2).toLongLong());
            } else {
                start = m.captured(1).toLongLong();
                if (!m.captured(2).isEmpty())
                    last = qMin(last, m.captured(2).toLongLong());
            }
        }
        if (start > last || start >= m_entry.length) {
            QByteArray h = "HTTP/1.1 416 Range Not Satisfiable\r\nContent-Range: bytes */" + QByteArray::number(m_entry.length)
                           + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
            m_socket->write(h);
            m_socket->disconnectFromHost();
            return;
        }

        QByteArray h = partial ? "HTTP/1.1 206 Partial Content\r\n" : "HTTP/1.1 200 OK\r\n";
        h += "Content-Type: " + m_entry.mime.toLatin1() + "\r\nAccept-Ranges: bytes\r\nContent-Length: "
             + QByteArray::number(last - start + 1) + "\r\n";
        if (partial)
            h += "Content-Range: bytes " + QByteArray::number(start) + "-" + QByteArray::number(last) + "/"
                 + QByteArray::number(m_entry.length) + "\r\n";
        h += "Connection: close\r\n\r\n";
        m_socket->write(h);
        if (headOnly) {
            m_socket->disconnectFromHost();
            return;
        }
        m_pos = start;
        m_last = last;
        fetchNext();
    }

    void fetchNext()
    {
        if (m_pos > m_last) {
            m_socket->disconnectFromHost();
            return;
        }
        const qint64 to = qMin(m_last, m_pos + kChunkSize - 1);
        QNetworkRequest req(QUrl(m_entry.url + QStringLiteral("&range=%1-%2").arg(m_pos).arg(to)));
        req.setHeader(QNetworkRequest::UserAgentHeader, m_entry.userAgent);
        req.setTransferTimeout(20000);
        m_reply = m_proxy->m_network.get(req);
        QPointer<QNetworkReply> reply = m_reply;
        connect(reply, &QNetworkReply::readyRead, this, [this, reply]() {
            const QByteArray data = reply->readAll();
            m_pos += data.size();
            m_socket->write(data);
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, to]() {
            const bool ok = reply->error() == QNetworkReply::NoError;
            const QByteArray rest = reply->readAll();
            if (!rest.isEmpty()) {
                m_pos += rest.size();
                m_socket->write(rest);
            }
            reply->deleteLater();
            if (m_reply == reply)
                m_reply = nullptr;
            if (!ok)
                qWarning() << "StreamProxy: upstream error" << reply->errorString() << reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
            if (!ok || m_pos <= to) { // upstream failed or came up short: close so the player retries
                m_socket->disconnectFromHost();
                return;
            }
            fetchNext();
        });
    }

    void abortUpstream()
    {
        if (m_reply) {
            m_reply->disconnect(this);
            m_reply->abort();
            m_reply->deleteLater();
            m_reply = nullptr;
        }
    }

    void respondError(int code, const char *text)
    {
        m_socket->write("HTTP/1.1 " + QByteArray::number(code) + " " + text + "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        m_socket->disconnectFromHost();
    }

    StreamProxy *m_proxy;
    QTcpSocket *m_socket;
    QByteArray m_request;
    bool m_started = false;
    Entry m_entry;
    qint64 m_pos = 0;
    qint64 m_last = 0;
    QPointer<QNetworkReply> m_reply;
};

StreamProxy::StreamProxy(QObject *parent) : QObject(parent), m_server(new QTcpServer(this))
{
    connect(m_server, &QTcpServer::newConnection, this, &StreamProxy::onNewConnection);
}

QString StreamProxy::add(const QString &upstreamUrl, qint64 length, const QString &mimeType, const QString &userAgent)
{
    if (!m_server->isListening() && !m_server->listen(QHostAddress::LocalHost, 0))
        return {};
    const QString id = QString::number(m_nextId++);
    m_entries.insert(id, Entry{upstreamUrl, length, mimeType, userAgent});
    return QStringLiteral("http://127.0.0.1:%1/%2").arg(m_server->serverPort()).arg(id);
}

void StreamProxy::clear()
{
    m_entries.clear();
}

void StreamProxy::onNewConnection()
{
    while (QTcpSocket *socket = m_server->nextPendingConnection())
        new Session(this, socket);
}
