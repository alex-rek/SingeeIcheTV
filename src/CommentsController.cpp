// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "CommentsController.h"

#include "innertube/TvClient.h"

#include <QJsonObject>
#include <QNetworkReply>
#include <QVariantMap>

CommentsController::CommentsController(QObject *parent) : QObject(parent) {}

void CommentsController::setAuth(AuthController *a)
{
    if (m_auth == a)
        return;
    m_auth = a;
    emit authChanged();
}

void CommentsController::cancel()
{
    ++m_generation;
    setBusy(false);
}

void CommentsController::load(const QString &videoId)
{
    ++m_generation;
    m_items.clear();
    m_next.clear();
    m_total.clear();
    m_error.clear();
    emit itemsChanged();
    if (videoId.isEmpty())
        return;
    post({{"videoId", videoId}}, true);
}

void CommentsController::loadMore()
{
    if (m_busy || m_next.isEmpty())
        return;
    post({{"continuation", m_next}}, false);
}

void CommentsController::post(const QJsonObject &extra, bool entry)
{
    const quint64 generation = ++m_generation;
    setBusy(true);
    if (m_auth && m_auth->signedIn()) {
        m_auth->withToken([this, extra, entry, generation](const QString &token) { send(extra, entry, token, generation); },
                          [this, extra, entry, generation](const QString &) { send(extra, entry, {}, generation); });
    } else {
        send(extra, entry, {}, generation); // comments are readable without an account
    }
}

void CommentsController::send(const QJsonObject &extra, bool entry, const QString &token, quint64 generation)
{
    if (generation != m_generation)
        return;
    QNetworkReply *reply = m_network.post(innertube::tvRequest(QStringLiteral("https://www.youtube.com/youtubei/v1/next"), token),
                                          innertube::tvRequestBody(extra));
    connect(reply, &QNetworkReply::finished, this, [this, reply, entry, generation]() {
        reply->deleteLater();
        if (generation != m_generation)
            return;
        const QByteArray data = reply->readAll();
        if (reply->error() != QNetworkReply::NoError && data.isEmpty()) {
            setBusy(false);
            m_error = tr("Не удалось загрузить комментарии");
            emit itemsChanged();
            return;
        }
        if (entry) {
            // First step: /next of the video names the comments section; its token loads the first page.
            const innertube::CommentsEntry e = innertube::parseCommentsEntry(data);
            m_total = e.count;
            if (e.token.isEmpty()) {
                setBusy(false);
                m_error = tr("Комментарии отключены или недоступны");
                emit itemsChanged();
                return;
            }
            post({{"continuation", e.token}}, false);
            return;
        }
        const innertube::CommentsPage page = innertube::parseCommentsPage(data);
        for (const innertube::Comment &c : page.comments)
            m_items.append(QVariantMap{{QStringLiteral("author"), c.author},
                                       {QStringLiteral("text"), c.text},
                                       {QStringLiteral("published"), c.published},
                                       {QStringLiteral("likes"), c.likes},
                                       {QStringLiteral("avatar"), c.avatar}});
        m_next = page.next;
        if (m_items.isEmpty())
            m_error = tr("Комментариев пока нет");
        setBusy(false);
        emit itemsChanged();
    });
}

void CommentsController::setBusy(bool b)
{
    if (m_busy == b)
        return;
    m_busy = b;
    emit busyChanged();
}
