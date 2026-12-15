// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace innertube {

struct Comment
{
    QString author;
    QString text;
    QString published; // "3 years ago"
    QString likes;     // "21", empty for none
    QString avatar;
};

struct CommentsPage
{
    QList<Comment> comments;
    QString next; // continuation of the next page, empty at the end
};

struct CommentsEntry
{
    QString token; // continuation that loads the first page, empty when comments are off for the video
    QString count; // "218"
};

// Finds the comments section of /youtubei/v1/next (engagementPanels "comment-item-section").
CommentsEntry parseCommentsEntry(const QByteArray &nextResponse);

// Parses a /next response that carried a comments continuation token (itemSectionContinuation).
CommentsPage parseCommentsPage(const QByteArray &json);

} // namespace innertube
