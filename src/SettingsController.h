// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

// User preferences, kept in the same ini file as the account.
class SettingsController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(int maxHeight READ maxHeight WRITE setMaxHeight NOTIFY maxHeightChanged)
    Q_PROPERTY(bool hardwareDecoding READ hardwareDecoding WRITE setHardwareDecoding NOTIFY hardwareDecodingChanged)
    Q_PROPERTY(bool startFullscreen READ startFullscreen WRITE setStartFullscreen NOTIFY startFullscreenChanged)
    Q_PROPERTY(bool sponsorBlock READ sponsorBlock WRITE setSponsorBlock NOTIFY sponsorBlockChanged)
    Q_PROPERTY(bool deArrow READ deArrow WRITE setDeArrow NOTIFY deArrowChanged)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(int revision READ revision NOTIFY valuesChanged) // bumps when any value() changes, for bindings

public:
    explicit SettingsController(QObject *parent = nullptr);

    // Free-form values of the settings pages (section on start, seek step, ...), stored under "ui/".
    Q_INVOKABLE QVariant value(const QString &key, const QVariant &defaultValue) const;
    Q_INVOKABLE void setValue(const QString &key, const QVariant &value);
    // Settings → Бэкап и восстановление: the preferences (never the sign-in) go to a JSON file next to the settings file.
    Q_INVOKABLE QString backupNow() const;
    Q_INVOKABLE QString restoreLatest();
    int revision() const { return m_revision; }

    int maxHeight() const { return m_maxHeight; }
    void setMaxHeight(int h);
    bool hardwareDecoding() const { return m_hardwareDecoding; }
    void setHardwareDecoding(bool on);
    bool startFullscreen() const { return m_startFullscreen; }
    void setStartFullscreen(bool on);
    bool sponsorBlock() const { return m_sponsorBlock; }
    void setSponsorBlock(bool on);
    bool deArrow() const { return m_deArrow; }
    void setDeArrow(bool on);
    QString version() const;

    // Read by code that runs before a controller exists (the player is configured once at start).
    static bool storedHardwareDecoding();
    static bool storedStartFullscreen();

signals:
    void valuesChanged();
    void maxHeightChanged();
    void hardwareDecodingChanged();
    void startFullscreenChanged();
    void sponsorBlockChanged();
    void deArrowChanged();

private:
    static void applyLocale();
    int m_revision = 0;
    int m_maxHeight = 1080;
    bool m_hardwareDecoding = true;
    bool m_startFullscreen = false;
    bool m_sponsorBlock = true;
    bool m_deArrow = true;
};
