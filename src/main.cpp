// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsController.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QIcon>
#include <QSettings>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSGRendererInterface>

#include <clocale>

int main(int argc, char *argv[])
{
    // MpvObject renders through the OpenGL render API, so force the OpenGL scene graph backend.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    // The native Windows style refuses custom control backgrounds; use the plain one everywhere.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("SingeeIcheTV"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/SingeeIcheTV/icons/app_icon.png")));
    QGuiApplication::setDesktopFileName(QStringLiteral("singeeichetv"));
    QGuiApplication::setApplicationVersion(QStringLiteral(SINGEEICHETV_VERSION));
    QGuiApplication::setOrganizationName(QStringLiteral("Artic Fox Apps"));

    // The app used to be called SmartIche: carry its settings (accounts, preferences) over once.
    {
        const QSettings oldSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Artic Fox Apps"),
                                    QStringLiteral("SmartIche"));
        const QSettings newSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("Artic Fox Apps"),
                                    QStringLiteral("SingeeIcheTV"));
        if (!QFile::exists(newSettings.fileName()) && QFile::exists(oldSettings.fileName())
            && QFile::copy(oldSettings.fileName(), newSettings.fileName())) {
            QFile::setPermissions(newSettings.fileName(), QFileDevice::ReadOwner | QFileDevice::WriteOwner);
        }
    }
    // libmpv requires the C numeric locale; Qt resets it on startup, so set it afterwards.
    std::setlocale(LC_NUMERIC, "C");

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("SingeeIcheTV - YouTube client for TV and desktop"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument(QStringLiteral("url"), QStringLiteral("Video URL or ID to play on start."));
    QCommandLineOption fullscreen(QStringLiteral("fullscreen"), QStringLiteral("Start in fullscreen (TV mode)."));
    parser.addOption(fullscreen);
    parser.process(app);

    QString start = parser.positionalArguments().value(0);
    // A bare 11-character ID is expanded to a watch URL.
    if (!start.isEmpty() && !start.contains(QLatin1Char('/')) && start.size() == 11)
        start = QStringLiteral("https://www.youtube.com/watch?v=") + start;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("startUrl"), start);
    engine.rootContext()->setContextProperty(QStringLiteral("startFullscreen"), parser.isSet(fullscreen) || SettingsController::storedStartFullscreen());
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     []() { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("SingeeIcheTV", "Main");

    return app.exec();
}
