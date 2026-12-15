// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "VideoListModel.h"

#include "DeArrow.h"

int VideoListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant VideoListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size())
        return {};
    const VideoItem &v = m_items.at(index.row());
    switch (role) {
    case VideoIdRole:   return v.videoId;
    case TitleRole:     return v.title;
    case ChannelRole:   return v.channel;
    case ViewsRole:     return v.views;
    case PublishedRole: return v.published;
    case DurationRole:  return v.duration;
    case ProgressRole:  return v.progress;
    case ThumbnailRole: return v.thumbnail;
    case IsShortRole:   return v.isShort;
    case IsPlaylistRole: return !v.playlistId.isEmpty();
    case IsChannelRole: return v.playlistId.startsWith(QLatin1String("UC"));
    default:            return {};
    }
}

QHash<int, QByteArray> VideoListModel::roleNames() const
{
    return {
        {VideoIdRole, "videoId"},
        {TitleRole, "title"},
        {ChannelRole, "channel"},
        {ViewsRole, "views"},
        {PublishedRole, "published"},
        {DurationRole, "duration"},
        {ProgressRole, "progress"},
        {ThumbnailRole, "thumbnail"},
        {IsShortRole, "isShort"},
        {IsPlaylistRole, "isPlaylist"},
        {IsChannelRole, "isChannel"},
    };
}

VideoListModel::VideoListModel(QObject *parent) : QAbstractListModel(parent)
{
    connect(DeArrow::instance(), &DeArrow::branded, this, &VideoListModel::applyBranding);
}

void VideoListModel::appendItems(const QList<VideoItem> &items)
{
    if (items.isEmpty())
        return;
    QList<VideoItem> branded = items;
    brand(branded);
    if (branded.isEmpty())
        return;
    beginInsertRows({}, static_cast<int>(m_items.size()), static_cast<int>(m_items.size() + branded.size() - 1));
    m_items.append(branded);
    endInsertRows();
}

void VideoListModel::setItems(const QList<VideoItem> &items)
{
    QList<VideoItem> branded = items;
    brand(branded);
    beginResetModel();
    m_items = branded;
    endResetModel();
}

// Replaces titles and thumbnails by DeArrow's when it is on (and asks for those it does not know yet).
void VideoListModel::brand(QList<VideoItem> &branded)
{
    // Shorts are not supported yet: they are left out of every list (so they cannot be played or end up in the history).
    branded.removeIf([](const VideoItem &item) { return item.isShort; });
    DeArrow *dearrow = DeArrow::instance();
    if (dearrow->enabled()) {
        for (VideoItem &item : branded) {
            if (item.videoId.isEmpty())
                continue;
            community::Branding b;
            if (dearrow->cached(item.videoId, &b)) {
                if (!b.title.isEmpty())
                    item.title = b.title;
                if (!b.thumbnailUrl.isEmpty())
                    item.thumbnail = b.thumbnailUrl;
            } else {
                dearrow->request(item.videoId);
            }
        }
    }
}

void VideoListModel::applyBranding(const QString &videoId, const QString &title, const QString &thumbnailUrl)
{
    for (int row = 0; row < m_items.size(); ++row) {
        VideoItem &item = m_items[row];
        if (item.videoId != videoId)
            continue;
        QList<int> roles;
        if (!title.isEmpty() && item.title != title) {
            item.title = title;
            roles << TitleRole;
        }
        if (!thumbnailUrl.isEmpty() && item.thumbnail != thumbnailUrl) {
            item.thumbnail = thumbnailUrl;
            roles << ThumbnailRole;
        }
        if (!roles.isEmpty())
            emit dataChanged(index(row), index(row), roles);
    }
}

QString VideoListModel::videoIdAt(int row) const
{
    return row >= 0 && row < m_items.size() ? m_items.at(row).videoId : QString();
}

QString VideoListModel::playlistAt(int row) const
{
    return row >= 0 && row < m_items.size() ? m_items.at(row).playlistId : QString();
}

QStringList VideoListModel::videoIds() const
{
    QStringList ids;
    for (const VideoItem &v : m_items)
        if (!v.videoId.isEmpty())
            ids.append(v.videoId);
    return ids;
}

int VideoListModel::indexOfVideo(const QString &videoId) const
{
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items.at(i).videoId == videoId)
            return i;
    return -1;
}
