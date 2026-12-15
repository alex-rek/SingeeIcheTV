// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

// Replies of the community services at sponsor.ajay.app: SponsorBlock (segments to skip) and DeArrow
// (crowd-sourced titles and thumbnails). Both are asked with the first 4 hex digits of the SHA-256 of the
// video id, so the service never learns which video is meant; the reply holds every video of that prefix.
namespace community {

QString hashPrefix(const QString &videoId);

struct SkipSegment
{
    QString uuid;
    QString category;
    double start = 0;
    double end = 0;
};

// Segments of one video that the player should jump over.
QList<SkipSegment> parseSkipSegments(const QByteArray &json, const QString &videoId);

struct Branding
{
    QString title;        // empty: keep the original title
    QString thumbnailUrl; // empty: keep the original thumbnail
};

Branding parseBranding(const QByteArray &json, const QString &videoId);

} // namespace community
