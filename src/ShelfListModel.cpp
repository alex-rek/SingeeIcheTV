// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "ShelfListModel.h"

int ShelfListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant ShelfListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case TitleRole: return row.title;
    case ItemsRole: return QVariant::fromValue(static_cast<QObject *>(row.model));
    default:        return {};
    }
}

QHash<int, QByteArray> ShelfListModel::roleNames() const
{
    return {{TitleRole, "title"}, {ItemsRole, "items"}};
}

namespace {
bool allShorts(const innertube::Shelf &shelf)
{
    for (const VideoItem &item : shelf.items)
        if (!item.isShort)
            return false;
    return true;
}
} // namespace

void ShelfListModel::setShelves(const QList<innertube::Shelf> &shelves)
{
    beginResetModel();
    for (const Row &row : std::as_const(m_rows))
        row.model->deleteLater();
    m_rows.clear();
    for (const innertube::Shelf &shelf : shelves) {
        if (allShorts(shelf))
            continue; // a Shorts shelf: Shorts are not shown yet
        auto *model = new VideoListModel(this);
        model->setScope(QStringLiteral("home"));
        model->setItems(shelf.items);
        m_rows.append({shelf.title, model, shelf.continuation});
    }
    endResetModel();
}

void ShelfListModel::appendShelves(const QList<innertube::Shelf> &all)
{
    QList<innertube::Shelf> shelves;
    for (const innertube::Shelf &shelf : all)
        if (!allShorts(shelf))
            shelves.append(shelf);
    if (shelves.isEmpty())
        return;
    beginInsertRows({}, static_cast<int>(m_rows.size()), static_cast<int>(m_rows.size() + shelves.size() - 1));
    for (const innertube::Shelf &shelf : shelves) {
        auto *model = new VideoListModel(this);
        model->setScope(QStringLiteral("home"));
        model->setItems(shelf.items);
        m_rows.append({shelf.title, model, shelf.continuation});
    }
    endInsertRows();
}

void ShelfListModel::appendToRow(int row, const QList<VideoItem> &items, const QString &token)
{
    if (row < 0 || row >= m_rows.size())
        return;
    m_rows[row].model->appendItems(items);
    m_rows[row].token = token;
}
