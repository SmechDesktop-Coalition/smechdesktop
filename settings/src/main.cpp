// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Backend.h"
#include "Catalog.h"
#include "SystemInfo.h"

#include <QCommandLineParser>
#include <QFile>
#include <QGuiApplication>
#include <QIcon>
#include <QLibraryInfo>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QImage>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

// Qt 6 cannot list the installed Quick Controls styles, so look for the KDE desktop style in the QML import paths.
static bool kdeDesktopStyleInstalled()
{
    QStringList dirs{QLibraryInfo::path(QLibraryInfo::QmlImportsPath)};
    for (const char *var : {"QML_IMPORT_PATH", "QML2_IMPORT_PATH"})
        dirs += QString::fromLocal8Bit(qgetenv(var)).split(QLatin1Char(':'), Qt::SkipEmptyParts);
    for (const QString &d : std::as_const(dirs)) {
        if (QFile::exists(d + QStringLiteral("/org/kde/desktop/qmldir")))
            return true;
    }
    return false;
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("smechdesktop-settings"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("SmechDesktop Settings"));
    QGuiApplication::setDesktopFileName(QStringLiteral("smechdesktop-settings"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/SmechDesktop/Settings/qml/smechdesktop-settings.svg")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Settings for SmechBar and the SmechDesktop session"));
    parser.addHelpOption();
    QCommandLineOption selfTest(QStringLiteral("self-test"), QStringLiteral("Load the window and exit (used by the tests)."));
    parser.addOption(selfTest);
    QCommandLineOption shot(QStringLiteral("screenshot"), QStringLiteral("Save a picture of the window to FILE and exit (for the documentation)."),
                            QStringLiteral("FILE"));
    parser.addOption(shot);
    QCommandLineOption shotPage(QStringLiteral("page"), QStringLiteral("The page for --screenshot: 0 taskbar, 1 appearance, 2 windows, 3 fonts, 4 input, 5 applications, 6 session, 7 system."),
                                QStringLiteral("N"), QStringLiteral("0"));
    parser.addOption(shotPage);
    QCommandLineOption withPending(QStringLiteral("with-pending"), QStringLiteral("For --screenshot: stage one change so the Apply bar shows."));
    parser.addOption(withPending);
    parser.process(app);

    // The desktop style follows the KDE color scheme (so the brand colors of SmechDesktop apply); fall back to Fusion.
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(kdeDesktopStyleInstalled() ? QStringLiteral("org.kde.desktop") : QStringLiteral("Fusion"));
    }

    Backend backend;
    SystemInfo systemInfo;
    Catalog catalog;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.rootContext()->setContextProperty(QStringLiteral("systemInfo"), &systemInfo);
    engine.rootContext()->setContextProperty(QStringLiteral("catalog"), &catalog);
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("SmechDesktop.Settings", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    if (parser.isSet(selfTest))
        QTimer::singleShot(300, &app, [] { QCoreApplication::exit(0); });
    if (parser.isSet(shot)) {
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        if (!window)
            return 1;
        window->setProperty("current", parser.value(shotPage).toInt());
        if (parser.isSet(withPending))
            backend.stage(QStringLiteral("bar"), QString(), QStringLiteral("labels"), QStringLiteral("true"));
        const QString file = parser.value(shot);
        QTimer::singleShot(1200, &app, [window, file] {
            const bool ok = window->grabWindow().save(file);
            QCoreApplication::exit(ok ? 0 : 1);
        });
    }
    return app.exec();
}
