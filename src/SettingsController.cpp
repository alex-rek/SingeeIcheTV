// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsController.h"

#include "DeArrow.h"

#include "innertube/TvClient.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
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
    applyLocale();
}

void SettingsController::applyLocale()
{
    QSettings s = makeSettings();
    innertube::setLocale(s.value(QStringLiteral("ui/language"), QStringLiteral("ru")).toString(),
                         s.value(QStringLiteral("ui/country"), QStringLiteral("US")).toString());
}

namespace {
QDir backupDir()
{
    QDir dir(QFileInfo(makeSettings().fileName()).absolutePath() + QStringLiteral("/backups"));
    dir.mkpath(QStringLiteral("."));
    return dir;
}
} // namespace

QString SettingsController::backupNow() const
{
    QSettings s = makeSettings();
    QJsonObject values;
    for (const QString &group : {QStringLiteral("ui"), QStringLiteral("settings")}) {
        s.beginGroup(group);
        for (const QString &key : s.childKeys())
            values.insert(group + QLatin1Char('/') + key, QJsonValue::fromVariant(s.value(key)));
        s.endGroup();
    }
    const QDir dir = backupDir();
    const QString path = dir.filePath(QStringLiteral("SingeeIcheTV-") + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")) + QStringLiteral(".json"));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return QStringLiteral("Не удалось создать файл:\n") + QDir::toNativeSeparators(path);
    file.write(QJsonDocument(QJsonObject{{"app", "SingeeIcheTV"}, {"version", version()}, {"values", values}}).toJson());
    return QStringLiteral("Готово. Резервная копия настроек (без входа в аккаунт):\n") + QDir::toNativeSeparators(path);
}

QString SettingsController::restoreLatest()
{
    const QDir dir = backupDir();
    const QStringList files = dir.entryList({QStringLiteral("SingeeIcheTV-*.json")}, QDir::Files, QDir::Name);
    if (files.isEmpty())
        return QStringLiteral("Резервных копий нет. Папка для них:\n") + QDir::toNativeSeparators(dir.absolutePath());
    QFile file(dir.filePath(files.last()));
    if (!file.open(QIODevice::ReadOnly))
        return QStringLiteral("Не удалось прочитать файл:\n") + QDir::toNativeSeparators(file.fileName());
    const QJsonObject doc = QJsonDocument::fromJson(file.readAll()).object();
    const QJsonObject values = doc.value(QStringLiteral("values")).toObject();
    if (doc.value(QStringLiteral("app")).toString() != QLatin1String("SingeeIcheTV") || values.isEmpty())
        return QStringLiteral("Файл не похож на резервную копию SingeeIcheTV:\n") + QDir::toNativeSeparators(file.fileName());
    QSettings s = makeSettings();
    for (auto it = values.begin(); it != values.end(); ++it)
        if (it.key().startsWith(QLatin1String("ui/")) || it.key().startsWith(QLatin1String("settings/")))
            s.setValue(it.key(), it.value().toVariant());
    s.sync();
    applyLocale();
    ++m_revision;
    emit valuesChanged();
    return QStringLiteral("Настройки восстановлены из файла:\n") + QDir::toNativeSeparators(file.fileName())
        + QStringLiteral("\n\nПерезапустите приложение, чтобы изменения вступили в силу.");
}

QVariant SettingsController::value(const QString &key, const QVariant &defaultValue) const
{
    return makeSettings().value(QStringLiteral("ui/") + key, defaultValue);
}

void SettingsController::setValue(const QString &key, const QVariant &value)
{
    makeSettings().setValue(QStringLiteral("ui/") + key, value);
    if (key == QLatin1String("language") || key == QLatin1String("country"))
        applyLocale();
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
