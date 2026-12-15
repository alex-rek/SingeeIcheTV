// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "VideoListModel.h"
#include "innertube/BrowseParser.h"

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

// Rows of the home feed: each row has a title and its own VideoListModel.
class ShelfListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Created by FeedController")

public:
    enum Role { TitleRole = Qt::UserRole + 1, ItemsRole };

    explicit ShelfListModel(QObject *parent = nullptr) : QAbstractListModel(parent) {}

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setShelves(const QList<innertube::Shelf> &shelves);
    void appendShelves(const QList<innertube::Shelf> &shelves);
    QString tokenAt(int row) const { return row >= 0 && row < m_rows.size() ? m_rows.at(row).token : QString(); }
    void appendToRow(int row, const QList<VideoItem> &items, const QString &token);

private:
    struct Row
    {
        QString title;
        VideoListModel *model;
        QString token;
    };
    QList<Row> m_rows;
};
