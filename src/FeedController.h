// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "AuthController.h"
#include "ShelfListModel.h"
#include "VideoListModel.h"

#include <QNetworkAccessManager>
#include <QJsonObject>
#include <QObject>
#include <QSet>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

class QNetworkReply;

// Signed-in feeds of the TV client: Home (rows of shelves) and Subscriptions (one grid with paging).
class FeedController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Kind kind READ kind WRITE setKind NOTIFY kindChanged)
    // Opens one page by browse id (for example a playlist, "VL...") instead of the kind's own feed; empty for the feed.
    Q_PROPERTY(QString topicId READ topicId WRITE setTopicId NOTIFY topicIdChanged) // browse id of a Topic feed (rows, like Home)
    Q_PROPERTY(QString browseId READ browseId WRITE setBrowseId NOTIFY browseIdChanged)
    Q_PROPERTY(AuthController *auth READ auth WRITE setAuth NOTIFY authChanged)
    Q_PROPERTY(ShelfListModel *shelves READ shelves CONSTANT)
    Q_PROPERTY(VideoListModel *grid READ grid CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool signInRequired READ signInRequired NOTIFY signInRequiredChanged)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY hasMoreChanged)
    // Header of a channel page: title, avatar, subtitle, subscribed, channelId (empty for other pages).
    Q_PROPERTY(QVariantMap channelInfo READ channelInfo NOTIFY channelInfoChanged)

public:
    // Home is a list of shelves; every other kind is one grid that pages in more items.
    enum Kind { Home, Subscriptions, History, Playlists, WatchLater, Liked, Topic, MyVideos, Channels, Kids };
    Q_ENUM(Kind)

    explicit FeedController(QObject *parent = nullptr);

    Kind kind() const { return m_kind; }
    void setKind(Kind k);
    QString browseId() const { return m_browseId; }
    void setBrowseId(const QString &id);
    AuthController *auth() const { return m_auth; }
    void setAuth(AuthController *auth);
    QString topicId() const { return m_topicId; }
    void setTopicId(const QString &id) { if (m_topicId != id) { m_topicId = id; emit topicIdChanged(); } }
    ShelfListModel *shelves() { return &m_shelves; }
    VideoListModel *grid() { return &m_grid; }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }
    bool signInRequired() const { return m_signInRequired; }
    bool hasMore() const { return !m_continuation.isEmpty(); }
    QVariantMap channelInfo() const { return m_channelInfo; }

    Q_INVOKABLE void load();     // (re)loads the first page
    Q_INVOKABLE void clear();    // forgets everything that was loaded (after the account changed)
    Q_INVOKABLE void loadMore(); // next page of the subscriptions grid, or the next rows of the home feed
    Q_INVOKABLE void loadMoreInRow(int row); // more videos for one row of the home feed
    Q_INVOKABLE void setSubscribed(bool subscribe); // (un)subscribes from the channel shown

signals:
    void topicIdChanged();
    void kindChanged();
    void browseIdChanged();
    void authChanged();
    void busyChanged();
    void errorChanged();
    void signInRequiredChanged();
    void hasMoreChanged();
    void channelInfoChanged();
    void subscribeFailed(const QString &message);

private:
    bool rowsMode() const { return (m_kind == Home || m_kind == Topic || m_kind == Kids) && m_browseId.isEmpty(); }
    void readChannels(const QByteArray &data);
    void loadKids();
    void readChannelHeader(const QByteArray &data);
    void post(const QJsonObject &extra, bool continuation);
    void onReply(QNetworkReply *reply, bool continuation);
    void setBusy(bool b);
    void setError(const QString &e);
    void setSignInRequired(bool v);

    QNetworkAccessManager m_network;
    ShelfListModel m_shelves;
    VideoListModel m_grid;
    AuthController *m_auth = nullptr;
    Kind m_kind = Home;
    QString m_browseId;
    bool m_busy = false;
    bool m_signInRequired = false;
    QString m_error;
    QString m_topicId;
    QString m_continuation;
    QSet<int> m_rowsLoading;
    QList<VideoItem> m_gridItems;
    QVariantMap m_channelInfo;
    QJsonObject m_subscribeParams;   // params of the subscribe / unsubscribe endpoints of the channel button
    QJsonObject m_unsubscribeParams;
    quint64 m_generation = 0; // drops answers of requests that were superseded
};
