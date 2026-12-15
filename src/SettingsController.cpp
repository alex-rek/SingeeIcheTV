// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsController.h"

#include "DeArrow.h"

#include <QCoreApplication>
#include <QSettings>

namespace {
QSettings makeSettings()
{
    return QSettings(QSettings::IniFormat, QSettings::UserScope,
                     QStringLiteral("Artic Fox Apps"), QStringLiteral("SingeeIcheTV"));
}
} // namespace

SettingsController::SettingsController(QObject *parent) : QObject(parent)
{
    QSettings s = makeSettings();
    m_maxHeight = s.value(QStringLiteral("settings/maxHeight"), 1080).toInt();
    m_hardwareDecoding = storedHardwareDecoding();
    m_startFullscreen = storedStartFullscreen();
    m_sponsorBlock = s.value(QStringLiteral("settings/sponsorBlock"), true).toBool();
    m_deArrow = DeArrow::storedEnabled();
}

QVariant SettingsController::value(const QString &key, const QVariant &defaultValue) const
{
    return makeSettings().value(QStringLiteral("ui/") + key, defaultValue);
}

void SettingsController::setValue(const QString &key, const QVariant &value)
{
    makeSettings().setValue(QStringLiteral("ui/") + key, value);
    ++m_revision;
    emit valuesChanged();
}

bool SettingsController::storedHardwareDecoding()
{
    return makeSettings().value(QStringLiteral("settings/hardwareDecoding"), true).toBool();
}

bool SettingsController::storedStartFullscreen()
{
    return makeSettings().value(QStringLiteral("settings/startFullscreen"), false).toBool();
}

void SettingsController::setMaxHeight(int h)
{
    if (m_maxHeight == h)
        return;
    m_maxHeight = h;
    makeSettings().setValue(QStringLiteral("settings/maxHeight"), h);
    emit maxHeightChanged();
}

void SettingsController::setHardwareDecoding(bool on)
{
    if (m_hardwareDecoding == on)
        return;
    m_hardwareDecoding = on;
    makeSettings().setValue(QStringLiteral("settings/hardwareDecoding"), on);
    emit hardwareDecodingChanged();
}

void SettingsController::setStartFullscreen(bool on)
{
    if (m_startFullscreen == on)
        return;
    m_startFullscreen = on;
    makeSettings().setValue(QStringLiteral("settings/startFullscreen"), on);
    emit startFullscreenChanged();
}

void SettingsController::setSponsorBlock(bool on)
{
    if (m_sponsorBlock == on)
        return;
    m_sponsorBlock = on;
    makeSettings().setValue(QStringLiteral("settings/sponsorBlock"), on);
    emit sponsorBlockChanged();
}

void SettingsController::setDeArrow(bool on)
{
    if (m_deArrow == on)
        return;
    m_deArrow = on;
    makeSettings().setValue(QStringLiteral("settings/deArrow"), on);
    DeArrow::instance()->setEnabled(on);
    emit deArrowChanged();
}

QString SettingsController::version() const
{
    return QCoreApplication::applicationVersion();
}
