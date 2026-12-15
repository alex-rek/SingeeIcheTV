// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "VideoListModel.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QtQml/qqmlregistration.h>

class QNetworkReply;

// Runs InnerTube searches (TVHTML5 client) and exposes the results to QML.
class SearchController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(VideoListModel *model READ model CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool includeShorts READ includeShorts WRITE setIncludeShorts NOTIFY includeShortsChanged)

public:
    explicit SearchController(QObject *parent = nullptr);

    VideoListModel *model() { return &m_model; }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }
    bool includeShorts() const { return m_includeShorts; }
    void setIncludeShorts(bool on);

    Q_INVOKABLE void search(const QString &query);

signals:
    void busyChanged();
    void errorChanged();
    void includeShortsChanged();

private:
    void onFinished(QNetworkReply *reply);
    void setBusy(bool busy);
    void setError(const QString &error);
    void applyFilter();

    QNetworkAccessManager m_network;
    VideoListModel m_model;
    QList<VideoItem> m_allItems;
    QNetworkReply *m_reply = nullptr;
    bool m_busy = false;
    bool m_includeShorts = false;
    QString m_error;
};
