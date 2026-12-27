// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "DesktopBackend.h"
#include "ConfigFile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QProcess>
#include <QStandardPaths>

static const char kFile[] = "/smechdesktop-branding.conf";

static QString configHome()
{
    const QString v = qEnvironmentVariable("XDG_CONFIG_HOME");
    return v.isEmpty() ? QDir::homePath() + QStringLiteral("/.config") : v;
}

DesktopBackend::DesktopBackend(QObject *parent) : QObject(parent)
{
    connect(&m_slides, &QTimer::timeout, this, &DesktopBackend::nextWallpaper);
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &DesktopBackend::reload);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &DesktopBackend::reload);
    reload();
}

QString DesktopBackend::userConfigPath()
{
    return configHome() + QLatin1String(kFile);
}

QString DesktopBackend::brandValue(const QString &key, const QString &fallback)
{
    QStringList dirs{configHome()};
    QStringList packaged;
    const QStringList all = qEnvironmentVariable("XDG_CONFIG_DIRS", QStringLiteral("/etc/xdg")).split(QLatin1Char(':'), Qt::SkipEmptyParts);
    for (const QString &d : all)
        (d.endsWith(QLatin1String("/smechdesktop/xdg")) ? packaged : dirs) << d;
    dirs += packaged; // packaged branding is the last fallback: /etc/xdg sets a flavor's or an admin's defaults
    const QString prefix = key + QLatin1Char('=');
    for (const QString &d : std::as_const(dirs)) {
        QFile f(d + QLatin1String(kFile));
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
            continue;
        const QStringList lines = QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'));
        for (const QString &line : lines) {
            if (line.startsWith(prefix)) {
                if (line.size() > prefix.size())
                    return line.mid(prefix.size());
                break;
            }
        }
    }
    return fallback;
}

void DesktopBackend::reload()
{
    // Watch first, read second: an edit made while we read still raises another event.
    watch();

    const QString folder = brandValue(QStringLiteral("WallpaperSlideshow"));
    const QStringList slides = pictures(folder);
    bool ok = false;
    int minutes = brandValue(QStringLiteral("WallpaperInterval")).toInt(&ok);
    minutes = ok ? qBound(1, minutes, 24 * 60) : 10;
    if (folder != m_slideFolder) {
        m_slideFolder = folder;
        m_slide = 0;
    }
    if (slides.size() < 2)
        m_slides.stop();
    else if (!m_slides.isActive() || m_slides.interval() != minutes * 60000)
        m_slides.start(minutes * 60000);

    QString image = qEnvironmentVariable("SMECHDESKTOP_WALLPAPER");
    if (image.isEmpty() && !slides.isEmpty())
        image = slides.at(m_slide % slides.size());
    if (image.isEmpty())
        image = brandValue(QStringLiteral("Wallpaper"));

    m_perOutput.clear();
    for (const QString &output : std::as_const(m_outputs)) {
        const QString own = brandValue(QStringLiteral("Wallpaper.") + output);
        if (!own.isEmpty() && QFileInfo(own).isFile())
            m_perOutput.insert(output, QUrl::fromLocalFile(own));
    }
    m_wallpaper = !image.isEmpty() && QFileInfo(image).isFile() ? QUrl::fromLocalFile(image) : QUrl();

    QString color = qEnvironmentVariable("SMECHDESKTOP_BG_COLOR");
    if (color.isEmpty())
        color = brandValue(QStringLiteral("BackgroundColor"), QStringLiteral("#2b2f36"));
    m_color = QColor::fromString(color);
    if (!m_color.isValid())
        m_color = QColor(0x2b, 0x2f, 0x36);

    m_mode = brandValue(QStringLiteral("WallpaperMode"), QStringLiteral("fill"));
    Q_EMIT changed();
}

// Editors and our own atomic writes replace the file, which drops the file watch, so watch the directory too.
void DesktopBackend::watch()
{
    const QString file = userConfigPath();
    if (QDir(configHome()).exists() && !m_watcher.directories().contains(configHome()))
        m_watcher.addPath(configHome());
    // Re-arm even when the path is still listed: after an atomic replace the watch points at the old file.
    if (m_watcher.files().contains(file))
        m_watcher.removePath(file);
    if (QFileInfo::exists(file))
        m_watcher.addPath(file);
}

static QString localPath(const QString &pathOrUrl)
{
    return pathOrUrl.startsWith(QLatin1String("file:")) ? QUrl(pathOrUrl).toLocalFile() : pathOrUrl;
}

QStringList DesktopBackend::pictures(const QString &folder)
{
    QStringList found;
    if (folder.isEmpty())
        return found;
    const QDir dir(folder);
    const QStringList names = dir.entryList({QStringLiteral("*.png"), QStringLiteral("*.jpg"), QStringLiteral("*.jpeg"),
                                             QStringLiteral("*.webp"), QStringLiteral("*.svg")}, QDir::Files, QDir::Name);
    for (const QString &name : names)
        found << dir.absoluteFilePath(name);
    return found;
}

void DesktopBackend::setOutputs(const QStringList &outputs)
{
    m_outputs = outputs;
    reload();
}

bool DesktopBackend::setOutputWallpaper(const QString &output, const QString &pathOrUrl)
{
    const QString path = localPath(pathOrUrl);
    if (!m_outputs.contains(output) || path.contains(QLatin1Char('\n')) || !QFileInfo(path).isAbsolute()
        || !QImageReader(path).canRead())
        return false;
    return write(QStringLiteral("Wallpaper.") + output, path);
}

bool DesktopBackend::setSlideshow(const QString &pathOrUrl)
{
    const QString folder = localPath(pathOrUrl);
    if (folder.contains(QLatin1Char('\n')) || !QFileInfo(folder).isAbsolute() || pictures(folder).isEmpty())
        return false;
    QStringList drop;
    for (const QString &output : std::as_const(m_outputs))
        drop << QStringLiteral("Wallpaper.") + output;
    return write(QStringLiteral("WallpaperSlideshow"), folder, drop);
}

void DesktopBackend::stopSlideshow()
{
    write(QStringLiteral("WallpaperSlideshow"), QString());
}

void DesktopBackend::nextWallpaper()
{
    ++m_slide;
    reload();
}

bool DesktopBackend::write(const QString &key, const QString &value, const QStringList &drop)
{
    ConfigFile config(userConfigPath());
    if (!config.load())
        return false;
    // Keys belong under [Branding], where Settings writes them.  Lines above any section (written by earlier
    // versions) would be read first and hide what either of us writes later.
    const QString section = QStringLiteral("Branding");
    for (const QString &other : drop) {
        config.remove(QString(), other);
        config.remove(section, other);
    }
    config.remove(QString(), key);
    config.setValue(section, key, value);
    if (!config.save())
        return false;
    reload();
    return true;
}

bool DesktopBackend::setWallpaper(const QString &pathOrUrl)
{
    const QString path = pathOrUrl.startsWith(QLatin1String("file:")) ? QUrl(pathOrUrl).toLocalFile() : pathOrUrl;
    // A newline would add keys to the file.
    if (path.contains(QLatin1Char('\n')) || !QFileInfo(path).isAbsolute() || !QImageReader(path).canRead())
        return false;
    // one picture for everything: the slideshow and the screens' own pictures end
    QStringList drop{QStringLiteral("WallpaperSlideshow")};
    for (const QString &output : std::as_const(m_outputs))
        drop << QStringLiteral("Wallpaper.") + output;
    return write(QStringLiteral("Wallpaper"), path, drop);
}

bool DesktopBackend::setMode(const QString &mode)
{
    static const QStringList modes{QStringLiteral("fill"), QStringLiteral("fit"), QStringLiteral("center"),
                                   QStringLiteral("stretch"), QStringLiteral("tile")};
    return modes.contains(mode) && write(QStringLiteral("WallpaperMode"), mode);
}

QString DesktopBackend::desktopDir()
{
    const QString v = qEnvironmentVariable("SMECHDESKTOP_DESKTOP_DIR");
    return v.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::DesktopLocation) : v;
}

QString DesktopBackend::unusedName(const QString &dir, const QString &stem, const QString &suffix)
{
    QString path = dir + QLatin1Char('/') + stem + suffix;
    for (int n = 2; QFileInfo::exists(path) || QFileInfo(path).isSymLink(); ++n)
        path = dir + QLatin1Char('/') + stem + QLatin1Char(' ') + QString::number(n) + suffix;
    return path;
}

QString DesktopBackend::newFolder()
{
    const QString dir = desktopDir();
    if (!QDir().mkpath(dir))
        return {};
    const QString path = unusedName(dir, QStringLiteral("New folder"), QString());
    return QDir().mkdir(path) ? path : QString();
}

QString DesktopBackend::newTextFile()
{
    const QString dir = desktopDir();
    if (!QDir().mkpath(dir))
        return {};
    const QString path = unusedName(dir, QStringLiteral("New file"), QStringLiteral(".txt"));
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::NewOnly) ? path : QString();
}

void DesktopBackend::openTerminal()
{
    const QString dir = desktopDir();
    QDir().mkpath(dir);
    for (const QString &name : {qEnvironmentVariable("TERMINAL"), QStringLiteral("x-terminal-emulator"),
                                QStringLiteral("konsole"), QStringLiteral("foot")}) {
        const QString exe = name.isEmpty() ? QString() : QStandardPaths::findExecutable(name);
        if (!exe.isEmpty() && QProcess::startDetached(exe, {}, dir))
            return;
    }
}

void DesktopBackend::openSettings(const QString &page)
{
    QStringList args;
    if (!page.isEmpty())
        args << QStringLiteral("--page") << page;
    QProcess::startDetached(QStringLiteral("smechdesktop-settings"), args);
}
