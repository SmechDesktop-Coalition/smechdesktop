// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "FilesModel.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickStyle>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(SmechUIPlugin)

// image://icon/<name>, from the icon theme.
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requested) override
    {
        const QString name = QUrl::fromPercentEncoding(id.toUtf8());
        QIcon icon = name.startsWith(QLatin1Char('/')) ? QIcon(name) : QIcon::fromTheme(name);
        if (icon.isNull())
            icon = QIcon::fromTheme(name.contains(QLatin1String("folder")) ? QStringLiteral("folder") : QStringLiteral("text-x-generic"));
        const QPixmap pixmap = icon.pixmap(requested.isValid() ? requested : QSize(64, 64));
        if (size)
            *size = pixmap.size();
        return pixmap;
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("smechdesktop-files"));
    QApplication::setApplicationDisplayName(QStringLiteral("Files"));
    QApplication::setDesktopFileName(QStringLiteral("org.smechdesktop.Files"));
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("system-file-manager")));
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
        QQuickStyle::setFallbackStyle(QStringLiteral("Fusion"));
    }

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("folder"), QStringLiteral("Folder to open: a path or a file: or trash: URL."));
    QCommandLineOption selfTest(QStringLiteral("self-test"), QStringLiteral("Load the window and exit (used by the tests)."));
    parser.addOption(selfTest);
    parser.process(app);

    FilesModel model;
    const QStringList args = parser.positionalArguments();
    model.openUrl(args.isEmpty() ? QUrl::fromLocalFile(QDir::homePath())
                                 : FilesModel::urlFromInput(args.first(), QUrl::fromLocalFile(QDir::currentPath())));

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("icon"), new IconProvider);
    engine.rootContext()->setContextProperty(QStringLiteral("files"), &model);
    engine.loadFromModule("SmechDesktop.Files", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    if (parser.isSet(selfTest))
        return 0;
    return app.exec();
}
