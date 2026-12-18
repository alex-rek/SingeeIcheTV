// SingeeIcheTV - native Linux YouTube client for TV and desktop
// Copyright (C) 2026 Artic Fox Apps
// SPDX-License-Identifier: GPL-3.0-or-later
#include "SettingsController.h"

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QIcon>
#include <QSettings>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSGRendererInterface>

#include <clocale>
#include <cstdio>
#include <cstdlib>

int main(int argc, char *argv[])
{
    // MpvObject renders through the OpenGL render API, so force the OpenGL scene graph backend.
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    // The native Windows style refuses custom control backgrounds; use the plain one everywhere.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        qputenv("QT_QUICK_CONTROLS_STYLE", "Basic");

    qputenv("QML_XHR_ALLOW_FILE_READ", "1"); // Loc.qml reads its own translation tables from the resources
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("SingeeIcheTV"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/SingeeIcheTV/icons/app_icon.png")));
    QGuiApplication::setDesktopFileName(QStringLiteral("singeeichetv"));
    QGuiApplication::setApplicationVersion(QStringLiteral(SINGEEICHETV_VERSION));
    QGuiApplication::setOrganizationName(QStringLiteral("Artic Fox Apps"));

    // Portable mode: a "portable.txt" next to the executable keeps the settings, the sign-in and the caches in a
    // "data" folder beside it instead of the user profile, so the folder can be moved or run from a USB stick.
    const QDir appDir(QCoreApplication::applicationDirPath());
    if (appDir.exists(QStringLiteral("portable.txt")))
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, appDir.filePath(QStringLiteral("data")));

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

    const int code = app.exec();
    // Tearing the engine down (libmpv's render context, its worker threads) can hang for good on Windows once the
    // window is gone, leaving an invisible process behind. Everything that must be saved is saved by now, so leave
    // right here without running the destructors.
    std::fflush(nullptr);
    std::_Exit(code);
}
