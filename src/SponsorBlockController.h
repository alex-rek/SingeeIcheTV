// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QVariantMap>

#include "CommunityParser.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QtQml/qqmlregistration.h>

// SponsorBlock: skips the sponsor, self-promotion, intro and similar segments that the community marked.
class SponsorBlockController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
    Q_PROPERTY(int segmentCount READ segmentCount NOTIFY segmentsChanged)

public:
    explicit SponsorBlockController(QObject *parent = nullptr) : QObject(parent) {}

    bool enabled() const { return m_enabled; }
    void setEnabled(bool on);
    int segmentCount() const { return static_cast<int>(m_segments.size()); }

    Q_INVOKABLE void load(const QString &videoId);
    Q_INVOKABLE void clear();
    // Called with the playback position; emits skipped() once when it enters a segment.
    Q_INVOKABLE void check(double position);
    // Segments shorter than this many seconds are not skipped.
    Q_PROPERTY(double minLength READ minLength WRITE setMinLength NOTIFY minLengthChanged)
    double minLength() const { return m_minLength; }
    void setMinLength(double s) { if (m_minLength != s) { m_minLength = s; emit minLengthChanged(); } }

    // What to do per category: "none", "skip", "notify" (skip and tell) or "confirm" (ask first).
    Q_PROPERTY(QVariantMap actions READ actions WRITE setActions NOTIFY actionsChanged)
    QVariantMap actions() const { return m_actions; }
    void setActions(const QVariantMap &a) { m_actions = a; emit actionsChanged(); }

    static QString labelFor(const QString &category);

signals:
    void minLengthChanged();
    void enabledChanged();
    void segmentsChanged();
    void actionsChanged();
    // The position entered a segment whose action is not "none".
    void segmentEntered(const QString &label, double to, const QString &action);

private:
    QVariantMap m_actions;
    double m_minLength = 0;
    QNetworkAccessManager m_network;
    bool m_enabled = true;
    QList<community::SkipSegment> m_segments;
    QString m_videoId;
    QString m_lastSkipped;
    quint64 m_generation = 0;
};
