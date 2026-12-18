// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "innertube/VideoItem.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

class VideoListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by SearchController")

public:
    enum Role {
        VideoIdRole = Qt::UserRole + 1,
        TitleRole,
        ChannelRole,
        ViewsRole,
        PublishedRole,
        DurationRole,
        ThumbnailRole,
        IsShortRole,
        IsPlaylistRole,
        IsChannelRole,
        ProgressRole
    };

    explicit VideoListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Where the list is shown ("home", "subs" or "other"): the Settings → Общие → «Скрывать содержимое» switches
    // of that place drop watched videos and live streams from the items that are loaded from now on.
    void setScope(const QString &scope) { m_scope = scope; }
    void setItems(const QList<VideoItem> &items);
    void appendItems(const QList<VideoItem> &items); // keeps the view where it is
    void applyBranding(const QString &videoId, const QString &title, const QString &thumbnailUrl); // DeArrow

    Q_INVOKABLE QString videoIdAt(int row) const;
    Q_INVOKABLE QString titleAt(int row) const { return row >= 0 && row < m_items.size() ? m_items.at(row).title : QString(); }
    Q_INVOKABLE int size() const { return rowCount(); }
    Q_INVOKABLE int indexOfVideo(const QString &videoId) const; // row of a video, -1 when absent
    Q_INVOKABLE QStringList videoIds() const; // playable ids in order (playlist tiles skipped), the player's queue
    Q_INVOKABLE QString playlistAt(int row) const; // browse id of a playlist tile, empty for videos

private:
    void brand(QList<VideoItem> &items) const;
    QString m_scope = QStringLiteral("other");
    QList<VideoItem> m_items;
};
