// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QThread>

#include <functional>

// Decodes the "n" query parameter of googlevideo URLs. Without it the server refuses range requests (HTTP 403).
// The work is done by yt-dlp's EJS solver (src/js, Unlicense) running in Qt's JavaScript engine on a worker thread that keeps one JavaScript session alive between videos:
// it parses the player script and runs the player's own n-transform function on each challenge value.
class NSigSolver : public QObject
{
    Q_OBJECT

public:
    explicit NSigSolver(QObject *parent = nullptr) : QObject(parent) {}
    ~NSigSolver() override;

    // Calls `done` (on the thread of this object) with the decoded values keyed by challenge, or with an error text.
    // `source` is the raw player script, or the preprocessed one from an earlier run when `preprocessed` is set (parsing
    // the raw script takes seconds, the preprocessed one a second or two the first time and almost nothing after that). When given a raw script, `done` also
    // receives its preprocessed form to be cached.
    using Done = std::function<void(const QHash<QString, QString> &solved, const QString &error, const QString &preprocessed)>;
    void solve(const QString &source, bool preprocessed, const QStringList &challenges, const Done &done);

    // The synchronous part, usable from tests and worker threads.
    static QHash<QString, QString> solveBlocking(const QString &source, bool preprocessed, const QStringList &challenges,
                                                 QString *error, QString *preprocessedOut);

    // Replaces the value of the "n" query parameter in a stream URL.
    static QString replaceN(const QString &url, const QString &newValue);
    static QString nValue(const QString &url);

private:
    class Session;
    class Worker;
    QThread *m_thread = nullptr;
    Worker *m_worker = nullptr;
};
