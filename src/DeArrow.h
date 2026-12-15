// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "CommunityParser.h"

#include <QHash>
#include <QNetworkAccessManager>
#include <QObject>
#include <QQueue>
#include <QSet>

// DeArrow: replaces clickbait titles and thumbnails of the video lists with the community's versions.
// One shared instance; lists ask for their videos and get branded() when an answer arrives.
class DeArrow : public QObject
{
    Q_OBJECT

public:
    static DeArrow *instance();

    bool enabled() const { return m_enabled; }
    void setEnabled(bool on);
    static bool storedEnabled();

    // True and fills `out` when the answer for the video is already known (an empty one means "no change").
    bool cached(const QString &videoId, community::Branding *out) const;
    void request(const QString &videoId);

signals:
    void branded(const QString &videoId, const QString &title, const QString &thumbnailUrl);

private:
    DeArrow();
    void pump();

    QNetworkAccessManager m_network;
    bool m_enabled = true;
    QHash<QString, community::Branding> m_cache;
    QQueue<QString> m_queue;
    QSet<QString> m_inFlight;
    int m_active = 0;
};
