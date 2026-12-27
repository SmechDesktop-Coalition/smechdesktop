// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "DesktopBackend.h"
#include "DesktopModel.h"

#include <LayerShellQt/window.h>

#include <QCommandLineParser>
#include <QDBusConnection>
#include <QGuiApplication>
#include <QHash>
#include <QIcon>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QUrl>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickView>
#include <QScreen>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(SmechUIPlugin)

// image://icon/<name or absolute path>, from the icon theme.
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requested) override
    {
        const QString name = QUrl::fromPercentEncoding(id.toUtf8());
        QIcon icon = name.startsWith(QLatin1Char('/')) ? QIcon(name) : QIcon::fromTheme(name);
        if (icon.isNull()) // our folder without the branding package, or a launcher naming an unknown icon
            icon = QIcon::fromTheme(name.contains(QLatin1String("folder")) ? QStringLiteral("folder") : QStringLiteral("text-x-generic"));
        const QPixmap pixmap = icon.pixmap(requested.isValid() ? requested : QSize(64, 64));
        if (size)
            *size = pixmap.size();
        return pixmap;
    }
};

// One background-layer window per output; the icons are on the primary one.
static QQuickView *makeView(QScreen *screen, DesktopBackend *backend, DesktopModel *files)
{
    auto *view = new QQuickView;
    view->setScreen(screen);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    view->setColor(backend->color());
    view->rootContext()->setContextProperty(QStringLiteral("desktop"), backend);
    view->rootContext()->setContextProperty(QStringLiteral("outputName"), screen->name());
    view->rootContext()->setContextProperty(QStringLiteral("severalOutputs"), QGuiApplication::screens().size() > 1);
    view->rootContext()->setContextProperty(QStringLiteral("files"), files);
    view->rootContext()->setContextProperty(QStringLiteral("showIcons"), screen == QGuiApplication::primaryScreen());
    view->engine()->addImageProvider(QStringLiteral("icon"), new IconProvider);
    view->loadFromModule("SmechDesktop.Desktop", "Desktop");

    if (QGuiApplication::platformName().startsWith(QLatin1String("wayland"))) {
        if (auto *layer = LayerShellQt::Window::get(view)) {
            using LW = LayerShellQt::Window;
            layer->setScope(QStringLiteral("smechdesktop-desktop"));
            layer->setLayer(LW::LayerBackground);
            layer->setAnchors(LW::Anchors(LW::AnchorTop | LW::AnchorBottom | LW::AnchorLeft | LW::AnchorRight));
            layer->setExclusiveZone(-1); // cover the whole output, under the bar
            layer->setKeyboardInteractivity(LW::KeyboardInteractivityOnDemand);
        }
    }
    view->setGeometry(screen->geometry());
    view->show();
    return view;
}

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("smechdesktop-desktop"));
    QGuiApplication::setDesktopFileName(QStringLiteral("smechdesktop-desktop"));
    QGuiApplication::setQuitOnLastWindowClosed(false);
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE"))
        QQuickStyle::setStyle(QStringLiteral("Fusion"));

    QCommandLineParser parser;
    parser.addHelpOption();
    QCommandLineOption selfTest(QStringLiteral("self-test"), QStringLiteral("Load the window and exit (used by the tests)."));
    parser.addOption(selfTest);
    parser.process(app);

    DesktopBackend backend;
    DesktopModel files(DesktopBackend::desktopDir(), DesktopBackend::userConfigPath().replace(QStringLiteral("branding.conf"), QStringLiteral("desktop-layout.json")));
    if (parser.isSet(selfTest)) {
        QScopedPointer<QQuickView> view(makeView(app.primaryScreen(), &backend, &files));
        return view->status() == QQuickView::Ready && view->rootObject() ? 0 : 1;
    }

    // The bus name doubles as the single-instance lock.
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (bus.isConnected()) {
        if (!bus.registerService(QStringLiteral("org.smechdesktop.Desktop"))) {
            qWarning("smechdesktop-desktop is already running");
            return 1;
        }
        bus.registerObject(QStringLiteral("/org/smechdesktop/Desktop"), &backend, QDBusConnection::ExportScriptableSlots);
    }

    QHash<QScreen *, QQuickView *> views;
    const auto outputs = [&]() {
        QStringList names;
        for (QScreen *s : app.screens())
            names << s->name();
        backend.setOutputs(names);
        for (QQuickView *view : std::as_const(views))
            view->rootContext()->setContextProperty(QStringLiteral("severalOutputs"), names.size() > 1);
    };
    const auto add = [&](QScreen *s) { views.insert(s, makeView(s, &backend, &files)); outputs(); };
    for (QScreen *s : app.screens())
        add(s);
    QObject::connect(&app, &QGuiApplication::screenAdded, &app, add);
    QObject::connect(&app, &QGuiApplication::screenRemoved, &app, [&](QScreen *s) { delete views.take(s); outputs(); });
    return app.exec();
}
