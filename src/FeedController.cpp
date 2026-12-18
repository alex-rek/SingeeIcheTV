// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Browse ids follow SmartTube's MediaServiceCore (GPL-3.0): browse/v2/BrowseApiHelper.kt.
#include "FeedController.h"

#include "innertube/BrowseParser.h"
#include "innertube/SearchParser.h"
#include "innertube/TvClient.h"

#include <QDebug>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSet>
#include <QUrl>

#include <memory>

namespace {
const char kBrowseUrl[] = "https://www.youtube.com/youtubei/v1/browse";
const char kHomeBrowseId[] = "default";
const char kSubscriptionsBrowseId[] = "FEsubscriptions";
} // namespace

FeedController::FeedController(QObject *parent) : QObject(parent), m_shelves(this), m_grid(this) {}

void FeedController::setKind(Kind k)
{
    if (m_kind == k)
        return;
    m_kind = k;
    m_grid.setScope(k == Subscriptions ? QStringLiteral("subs") : QStringLiteral("other"));
    emit kindChanged();
}

void FeedController::setBrowseId(const QString &id)
{
    if (m_browseId == id)
        return;
    m_browseId = id;
    emit browseIdChanged();
}

void FeedController::setAuth(AuthController *auth)
{
    if (m_auth == auth)
        return;
    m_auth = auth;
    emit authChanged();
}

void FeedController::load()
{
    m_continuation.clear();
    emit hasMoreChanged();
    if (!m_browseId.isEmpty()) {
        post({{"browseId", m_browseId}}, false);
        return;
    }
    switch (m_kind) {
    case Home: post({{"browseId", QString::fromLatin1(kHomeBrowseId)}}, false); break;
    case Subscriptions: post({{"browseId", QString::fromLatin1(kSubscriptionsBrowseId)}}, false); break;
    case History: post({{"browseId", QStringLiteral("FEhistory")}}, false); break;
    case Playlists: post({{"browseId", QStringLiteral("FEplaylist_aggregation")}}, false); break;
    case Kids: loadKids(); break;
    case Topic: post({{"browseId", m_topicId}}, false); break;
    case MyVideos: post({{"browseId", QStringLiteral("FEmy_videos")}}, false); break;
    case Channels: post({{"browseId", QString::fromLatin1(kSubscriptionsBrowseId)}}, false); break;
    case WatchLater: post({{"browseId", QStringLiteral("VLWL")}}, false); break;
    case Liked: post({{"browseId", QStringLiteral("VLLL")}}, false); break;
    }
}

void FeedController::clear()
{
    ++m_generation; // drops replies that are still on the way
    m_rowsLoading.clear();
    setBusy(false);
    m_continuation.clear();
    m_gridItems.clear();
    m_browseId.clear();
    if (!m_channelInfo.isEmpty()) {
        m_channelInfo.clear();
        emit channelInfoChanged();
    }
    m_grid.setItems({});
    m_shelves.setShelves({});
    setError({});
    setSignInRequired(false);
    emit browseIdChanged();
    emit hasMoreChanged();
}

void FeedController::loadMore()
{
    if (m_busy || m_continuation.isEmpty())
        return;
    post({{"continuation", m_continuation}}, true);
}

// YouTube Kids has no feed the TV client can open, so the kids section is a few searches for children's videos.
void FeedController::loadKids()
{
    struct Query { const char *title; const char *text; };
    static const Query queries[] = {
        {"Мультфильмы", "мультфильмы для детей"},
        {"Детские песни", "детские песни для малышей"},
        {"Сказки", "сказки для детей мультик"},
        {"Развивающие видео", "развивающие мультики для детей"},
        {"Союзмультфильм", "советские мультфильмы союзмультфильм"},
        {"Disney", "Disney cartoon for kids"},
        {"Cartoon", "cartoon for kids"},
    };
    const quint64 generation = ++m_generation;
    setError({});
    setBusy(true);
    constexpr int n = sizeof(queries) / sizeof(queries[0]);
    auto results = std::make_shared<QList<innertube::Shelf>>(n);
    auto pending = std::make_shared<int>(n);
    for (int i = 0; i < n; ++i) {
        (*results)[i].title = QString::fromUtf8(queries[i].title);
        QNetworkReply *reply = m_network.post(innertube::tvRequest(QStringLiteral("https://www.youtube.com/youtubei/v1/search")),
                                              innertube::tvRequestBody({{"query", QString::fromUtf8(queries[i].text)}}));
        connect(reply, &QNetworkReply::finished, this, [this, reply, i, results, pending, generation]() {
            reply->deleteLater();
            if (generation != m_generation)
                return;
            if (reply->error() == QNetworkReply::NoError)
                (*results)[i].items = innertube::parseSearchResponse(reply->readAll());
            if (--*pending > 0)
                return;
            QList<innertube::Shelf> shelves;
            for (const innertube::Shelf &s : std::as_const(*results))
                if (!s.items.isEmpty())
                    shelves.append(s);
            m_shelves.setShelves(shelves);
            setBusy(false);
        });
    }
}

void FeedController::loadMoreInRow(int row)
{
    const QString token = m_shelves.tokenAt(row);
    if (token.isEmpty() || m_rowsLoading.contains(row) || !m_auth)
        return;
    m_rowsLoading.insert(row);
    const quint64 generation = m_generation;
    m_auth->withToken(
        [this, row, token, generation](const QString &accessToken) {
            if (generation != m_generation) {
                m_rowsLoading.remove(row);
                return;
            }
            QNetworkReply *reply = m_network.post(innertube::tvRequest(QString::fromLatin1(kBrowseUrl), accessToken),
                                                  innertube::tvRequestBody({{"continuation", token}}));
            connect(reply, &QNetworkReply::finished, this, [this, reply, row, generation]() {
                reply->deleteLater();
                m_rowsLoading.remove(row);
                if (generation != m_generation)
                    return;
                const QByteArray body = reply->readAll();
                if (reply->error() != QNetworkReply::NoError) {
                    qWarning() << "FeedController: row continuation failed:" << reply->errorString() << body.left(300);
                    return;
                }
                const innertube::BrowseResult result = innertube::parseContinuationResponse(body);
                QList<VideoItem> items;
                for (const innertube::Shelf &shelf : result.shelves)
                    items.append(shelf.items);
                m_shelves.appendToRow(row, items, result.continuation);
            });
        },
        [this, row](const QString &) { m_rowsLoading.remove(row); });
}

void FeedController::post(const QJsonObject &extra, bool continuation)
{
    if (!m_auth) {
        setError(tr("Внутренняя ошибка: нет аккаунта"));
        return;
    }
    const quint64 generation = ++m_generation;
    setError({});
    setBusy(true);

    m_auth->withTokenOrAnonymous(
        [this, extra, continuation, generation](const QString &token) {
            if (generation != m_generation)
                return;
            QNetworkReply *reply = m_network.post(
                innertube::tvRequest(QString::fromLatin1(kBrowseUrl), token), innertube::tvRequestBody(extra));
            connect(reply, &QNetworkReply::finished, this, [this, reply, continuation, generation]() {
                reply->deleteLater();
                if (generation != m_generation)
                    return;
                onReply(reply, continuation);
            });
        },
        [this, generation](const QString &message) {
            if (generation != m_generation)
                return;
            setBusy(false);
            setSignInRequired(true);
            setError(message);
        });
}

void FeedController::onReply(QNetworkReply *reply, bool continuation)
{
    setBusy(false);
    const QByteArray data = reply->readAll();
    if (reply->error() != QNetworkReply::NoError && data.isEmpty()) {
        setError(reply->errorString());
        return;
    }

    if (qEnvironmentVariableIsSet("SINGEEICHETV_DUMP_FEEDS")) {
        // Debug aid for the response layouts: writes the raw reply next to the log (never contains the token).
        QFile dump(QStringLiteral("/tmp/singeeichetv_feed_%1_%2.json").arg(int(m_kind)).arg(continuation ? "more" : "first"));
        if (dump.open(QIODevice::WriteOnly))
            dump.write(data);
    }
    innertube::BrowseResult result =
        continuation ? innertube::parseContinuationResponse(data) : innertube::parseBrowseResponse(data);
    setSignInRequired(result.signInRequired && !(m_auth && m_auth->signedIn())); // an empty list of a signed-in account may carry a promo too
    if (!continuation && m_browseId.startsWith(QLatin1String("UC")))
        readChannelHeader(data);

    if (m_kind == Topic) { // like SmartTube, the topic sections (Music, Sports...) offer plain videos only, no albums or playlists
        QList<innertube::Shelf> kept;
        for (innertube::Shelf shelf : std::as_const(result.shelves)) {
            shelf.items.removeIf([](const VideoItem &v) { return v.videoId.isEmpty(); });
            if (!shelf.items.isEmpty())
                kept.append(shelf);
        }
        result.shelves = kept;
    }

    if (continuation && rowsMode()) {
        m_shelves.appendShelves(result.shelves);
    } else if (continuation) {
        for (const innertube::Shelf &shelf : result.shelves)
            m_gridItems.append(shelf.items);
        m_grid.setItems(m_gridItems);
    } else if (m_kind == Channels && m_browseId.isEmpty()) {
        readChannels(data);
    } else if (rowsMode()) {
        m_shelves.setShelves(result.shelves);
    } else {
        m_gridItems.clear();
        for (const innertube::Shelf &shelf : result.shelves)
            m_gridItems.append(shelf.items);
        m_grid.setItems(m_gridItems);
    }

    m_continuation = result.continuation;
    emit hasMoreChanged();
    setError(result.signInRequired && m_auth && m_auth->signedIn() ? QString() : result.error);
}

// The channels one follows are the tabs of the subscriptions page (each carries its channel id in the params).
void FeedController::readChannels(const QByteArray &data)
{
    const QJsonArray tabs = QJsonDocument::fromJson(data)["contents"]["tvBrowseRenderer"]["content"]["tvSecondaryNavRenderer"]["sections"][0]["tvSecondaryNavSectionRenderer"]["tabs"].toArray();
    QList<VideoItem> items;
    VideoItem all;
    all.title = QStringLiteral("Все");
    all.playlistId = QString::fromLatin1(kSubscriptionsBrowseId); // the feed of every subscription
    QSet<QString> seen;
    bool afterAll = false;
    QList<VideoItem> recent; // the block before the A-Z marker lists only the most recent channels
    bool first = true;
    for (const QJsonValue tab : tabs) {
        const QJsonValue t = tab["tabRenderer"];
        const QString params = QUrl::fromPercentEncoding(t["endpoint"]["browseEndpoint"]["params"].toString().toLatin1());
        if (!t["endpoint"]["browseEndpoint"]["params"].isString()) {
            if (first) { first = false; continue; } // "All"
            if (afterAll) break;
            afterAll = true; // the A-Z marker: the list repeats, sorted by name and complete
            recent = items;
            items.clear();
            seen.clear();
            continue;
        }
        first = false;
        const QByteArray raw = QByteArray::fromBase64(params.toLatin1(), QByteArray::Base64Encoding | QByteArray::AbortOnBase64DecodingErrors);
        const int at = raw.indexOf("UC");
        const QString channelId = at >= 0 ? QString::fromLatin1(raw.mid(at, 24)) : QString();
        if (channelId.size() != 24 || seen.contains(channelId))
            continue;
        seen.insert(channelId);
        VideoItem item;
        item.title = t["title"].toString();
        item.playlistId = channelId; // opens the channel page inside the grid, like a playlist tile
        QString avatar = t["thumbnail"]["thumbnails"].toArray().last()["url"].toString();
        if (avatar.startsWith(QLatin1String("//")))
            avatar.prepend(QStringLiteral("https:"));
        item.thumbnail = avatar;
        items.append(item);
    }
    if (items.isEmpty() || (afterAll && items.size() < recent.size()))
        items = recent;
    items.prepend(all);
    m_gridItems = items;
    m_grid.setItems(m_gridItems);
}

void FeedController::readChannelHeader(const QByteArray &data)
{
    const QJsonObject header = QJsonDocument::fromJson(data)["contents"]["tvBrowseRenderer"]["content"]["tvSurfaceContentRenderer"]["header"]["channelHeaderRenderer"].toObject();
    if (header.isEmpty())
        return;
    auto text = [](const QJsonValue &v) {
        QString s = v["simpleText"].toString();
        if (s.isEmpty())
            for (const QJsonValue run : v["runs"].toArray())
                s += run["text"].toString();
        return s;
    };
    QStringList sub;
    for (const QJsonValue item : header["subtitle"]["lineRenderer"]["items"].toArray())
        sub << text(item["lineItemRenderer"]["text"]);
    QJsonObject button;
    for (const QJsonValue b : header["buttons"].toArray())
        if (b["subscribeButtonRenderer"].isObject())
            button = b["subscribeButtonRenderer"].toObject();
    m_subscribeParams = {};
    m_unsubscribeParams = {};
    for (const QJsonValue ep : button["serviceEndpoints"].toArray()) {
        if (ep["authDeterminedCommand"]["authenticatedCommand"]["subscribeEndpoint"].isObject())
            m_subscribeParams = ep["authDeterminedCommand"]["authenticatedCommand"]["subscribeEndpoint"].toObject();
        if (ep["unsubscribeEndpoint"].isObject())
            m_unsubscribeParams = ep["unsubscribeEndpoint"].toObject();
    }
    const QJsonArray avatars = header["avatar"]["thumbnails"].toArray();
    m_channelInfo = {{QStringLiteral("channelId"), m_browseId},
                     {QStringLiteral("title"), text(header["title"])},
                     {QStringLiteral("subtitle"), sub.join(QLatin1Char(' '))},
                     {QStringLiteral("avatar"), avatars.isEmpty() ? QString() : avatars.last()["url"].toString()},
                     {QStringLiteral("canSubscribe"), !button.isEmpty()},
                     {QStringLiteral("subscribed"), button["subscribed"].toBool()}};
    emit channelInfoChanged();
}

void FeedController::setSubscribed(bool subscribe)
{
    const QString channelId = m_channelInfo.value(QStringLiteral("channelId")).toString();
    if (!m_auth || channelId.isEmpty())
        return;
    QJsonObject body = subscribe ? m_subscribeParams : m_unsubscribeParams;
    if (body.isEmpty())
        body = {{"channelIds", QJsonArray{channelId}}};
    const QString url = QStringLiteral("https://www.youtube.com/youtubei/v1/subscription/%1").arg(subscribe ? "subscribe" : "unsubscribe");
    const quint64 generation = m_generation;
    m_auth->withToken(
        [this, body, url, subscribe, generation](const QString &token) {
            QNetworkReply *reply = m_network.post(innertube::tvRequest(url, token), innertube::tvRequestBody(body));
            connect(reply, &QNetworkReply::finished, this, [this, reply, subscribe, generation]() {
                reply->deleteLater();
                if (reply->error() != QNetworkReply::NoError) {
                    qWarning() << "FeedController: subscribe request failed:" << reply->errorString();
                    emit subscribeFailed(tr("Не удалось изменить подписку"));
                    return;
                }
                if (generation != m_generation)
                    return;
                m_channelInfo[QStringLiteral("subscribed")] = subscribe;
                emit channelInfoChanged();
            });
        },
        [this](const QString &message) { emit subscribeFailed(message); });
}

void FeedController::setBusy(bool b)
{
    if (m_busy == b)
        return;
    m_busy = b;
    emit busyChanged();
}

void FeedController::setError(const QString &e)
{
    if (m_error == e)
        return;
    m_error = e;
    emit errorChanged();
}

void FeedController::setSignInRequired(bool v)
{
    if (m_signInRequired == v)
        return;
    m_signInRequired = v;
    emit signInRequiredChanged();
}
