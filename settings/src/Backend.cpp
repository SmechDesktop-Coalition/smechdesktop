// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Backend.h"

#include "ConfigFile.h"

#include <QScreen>
#include <QGuiApplication>
#include <QDBusConnection>
#include <QDBusArgument>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDBusMessage>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>

#include <algorithm>
#include <QScopeGuard>
#include <QSet>
#include <QStandardPaths>
#include <algorithm>

namespace
{
const QStringList kBorderSizes = {QStringLiteral("None"),   QStringLiteral("NoSides"), QStringLiteral("Tiny"),     QStringLiteral("Normal"),
                                  QStringLiteral("Large"),  QStringLiteral("VeryLarge"), QStringLiteral("Huge"), QStringLiteral("VeryHuge"),
                                  QStringLiteral("Oversized")};
const QStringList kFocusPolicies = {QStringLiteral("ClickToFocus"), QStringLiteral("FocusFollowsMouse"), QStringLiteral("FocusUnderMouse"),
                                    QStringLiteral("FocusStrictlyUnderMouse")};
const QSet<QString> kBrandColors = {QStringLiteral("BackgroundColor"), QStringLiteral("SurfaceColor"), QStringLiteral("AccentColor"),
                                    QStringLiteral("TextColor")};
const QStringList kLayoutSwitchers = {QString(),
                                      QStringLiteral("grp:alt_shift_toggle"),
                                      QStringLiteral("grp:ctrl_shift_toggle"),
                                      QStringLiteral("grp:win_space_toggle"),
                                      QStringLiteral("grp:alt_space_toggle"),
                                      QStringLiteral("grp:ctrl_alt_toggle"),
                                      QStringLiteral("grp:caps_toggle")};
const QStringList kFontKeys = {QStringLiteral("font"), QStringLiteral("menuFont"), QStringLiteral("toolBarFont"), QStringLiteral("fixed"),
                               QStringLiteral("smallestReadableFont")};
// The default-application slots: the types a page may set.
const QStringList kMimeTypes = {QStringLiteral("x-scheme-handler/http"), QStringLiteral("x-scheme-handler/https"), QStringLiteral("text/html"),
                                QStringLiteral("inode/directory"),       QStringLiteral("x-scheme-handler/mailto"), QStringLiteral("text/plain"),
                                QStringLiteral("application/pdf"),       QStringLiteral("image/png"),             QStringLiteral("image/jpeg"),
                                QStringLiteral("video/mp4"),             QStringLiteral("audio/mpeg")};
const QStringList kAnchors = {QStringLiteral("top-left"),    QStringLiteral("top-center"),    QStringLiteral("top-right"),
                              QStringLiteral("center-left"), QStringLiteral("center"),        QStringLiteral("center-right"),
                              QStringLiteral("bottom-left"), QStringLiteral("bottom-center"), QStringLiteral("bottom-right")};

constexpr int kBarValueMax = 250; // SmechBar reads smechbar.conf with a 256-byte value buffer
const QString kIdleFile = QStringLiteral("smechdesktop-idle.desktop");
const QString kDesktopEntry = QStringLiteral("Desktop Entry");

bool isBool(const QString &v)
{
    return v == QLatin1String("true") || v == QLatin1String("false");
}
bool inRange(const QString &v, int lo, int hi)
{
    bool ok = false;
    const int n = v.toInt(&ok);
    return ok && n >= lo && n <= hi;
}
bool isAutostart(const QString &file)
{
    return file.startsWith(QLatin1String("autostart:"));
}
QString autostartName(const QString &file)
{
    return file.mid(QStringLiteral("autostart:").size());
}
} // namespace

Backend::Backend(const QString &root, QObject *parent)
    : QObject(parent)
    , m_root(root.endsWith(QLatin1Char('/')) ? root.chopped(1) : root)
    , m_catalog(root)
{
}

QString Backend::idOf(const QString &file, const QString &section, const QString &key)
{
    return file + QLatin1Char('|') + section + QLatin1Char('|') + key;
}

QString Backend::userPath(const QString &file) const
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (file == QLatin1String("bar"))
        return base + QStringLiteral("/smechbar/smechbar.conf");
    if (file == QLatin1String("brand"))
        return base + QStringLiteral("/smechdesktop-branding.conf");
    if (file == QLatin1String("kwin"))
        return base + QStringLiteral("/kwinrc");
    if (file == QLatin1String("kbd"))
        return base + QStringLiteral("/kxkbrc");
    if (file == QLatin1String("input"))
        return base + QStringLiteral("/kcminputrc");
    if (file == QLatin1String("globals"))
        return base + QStringLiteral("/kdeglobals");
    if (file == QLatin1String("mime"))
        return base + QStringLiteral("/mimeapps.list");
    if (file == QLatin1String("mako"))
        return base + QStringLiteral("/mako/config");
    if (isAutostart(file)) {
        const QString name = autostartName(file);
        static const QRegularExpression ok(QStringLiteral("^[A-Za-z0-9._-]+\\.desktop$"));
        return ok.match(name).hasMatch() ? base + QStringLiteral("/autostart/") + name : QString();
    }
    return QString();
}

QStringList Backend::packagedDirs(const QString &file) const
{
    QStringList dirs = QString::fromLocal8Bit(qgetenv("XDG_CONFIG_DIRS")).split(QLatin1Char(':'), Qt::SkipEmptyParts);
    dirs << m_root + QStringLiteral("/usr/share/smechdesktop/xdg") << m_root + QStringLiteral("/etc/xdg");
    dirs.removeDuplicates();
    // Branding only: the packaged directory is the last fallback, so a flavor's or an admin's file in /etc/xdg wins
    // (the same rule as libexec/smechdesktop-brand).
    if (file == QLatin1String("brand")) {
        std::stable_partition(dirs.begin(), dirs.end(), [](const QString &d) { return !d.endsWith(QLatin1String("/smechdesktop/xdg")); });
    }
    return dirs;
}

QString Backend::packagedPath(const QString &file, const QString &dir) const
{
    if (file == QLatin1String("brand"))
        return dir + QStringLiteral("/smechdesktop-branding.conf");
    if (file == QLatin1String("kwin"))
        return dir + QStringLiteral("/kwinrc");
    if (file == QLatin1String("kbd"))
        return dir + QStringLiteral("/kxkbrc");
    if (file == QLatin1String("input"))
        return dir + QStringLiteral("/kcminputrc");
    if (file == QLatin1String("globals"))
        return dir + QStringLiteral("/kdeglobals");
    if (file == QLatin1String("mako"))
        return dir + QStringLiteral("/mako/config");
    if (isAutostart(file))
        return dir + QStringLiteral("/autostart/") + autostartName(file);
    return QString(); // smechbar.conf and mimeapps.list have no packaged file
}

// ---------------------------------------------------------------- reading
QString Backend::idleExec(int minutes)
{
    return QStringLiteral("swayidle -w timeout %1 \"loginctl lock-session\" before-sleep \"loginctl lock-session\"").arg(minutes * 60);
}

QString Backend::readIdleMinutes(const QString &fallback) const
{
    const QString file = QStringLiteral("autostart:") + kIdleFile;
    QStringList candidates{userPath(file)};
    for (const QString &d : packagedDirs())
        candidates << packagedPath(file, d);
    for (const QString &p : std::as_const(candidates)) {
        if (!QFileInfo::exists(p))
            continue;
        ConfigFile f(p);
        f.load();
        if (f.value(kDesktopEntry, QStringLiteral("Hidden")) == QLatin1String("true"))
            return QStringLiteral("0");
        static const QRegularExpression timeout(QStringLiteral("timeout\\s+(\\d+)"));
        const auto m = timeout.match(f.value(kDesktopEntry, QStringLiteral("Exec")));
        if (m.hasMatch())
            return QString::number(m.captured(1).toInt() / 60);
    }
    return fallback;
}

QString Backend::read(const QString &file, const QString &section, const QString &key, const QString &fallback) const
{
    if (file == QLatin1String("lock") && key == QLatin1String("idle_minutes"))
        return readIdleMinutes(fallback);
    const QString user = userPath(file);
    if (user.isEmpty())
        return fallback;
    ConfigFile uf(user);
    uf.load();
    if (uf.contains(section, key))
        return uf.value(section, key);
    for (const QString &dir : packagedDirs(file)) {
        const QString p = packagedPath(file, dir);
        if (p.isEmpty())
            continue;
        ConfigFile pf(p);
        pf.load();
        if (pf.contains(section, key))
            return pf.value(section, key);
    }
    return fallback;
}

// ---------------------------------------------------------------- what can be changed
bool Backend::knownSetting(const QString &file, const QString &section, const QString &key) const
{
    if (file == QLatin1String("bar") && section.isEmpty())
        return QStringList{QStringLiteral("labels"), QStringLiteral("week_starts_sunday"), QStringLiteral("pinned"), QStringLiteral("network_command")}.contains(key);
    if (file == QLatin1String("brand") && section == QLatin1String("Branding"))
        return kBrandColors.contains(key) || key == QLatin1String("Wallpaper");
    if (file == QLatin1String("kwin")) {
        return (section == QLatin1String("org.kde.kdecoration2") && (key == QLatin1String("ButtonsOnRight") || key == QLatin1String("BorderSize")))
            || (section == QLatin1String("Windows") && key == QLatin1String("FocusPolicy")) || (section == QLatin1String("Desktops") && key == QLatin1String("Number"))
            || (section == QLatin1String("Plugins") && key == QLatin1String("blurEnabled"));
    }
    if (file == QLatin1String("kbd") && section == QLatin1String("Layout"))
        return key == QLatin1String("Use") || key == QLatin1String("LayoutList") || key == QLatin1String("Options");
    if (file == QLatin1String("input") && section == QLatin1String("Mouse"))
        return key == QLatin1String("cursorTheme") || key == QLatin1String("cursorSize");
    if (file == QLatin1String("globals")) {
        return (section == QLatin1String("General") && (kFontKeys.contains(key) || key == QLatin1String("TerminalService")))
            || (section == QLatin1String("Icons") && key == QLatin1String("Theme")) || (section == QLatin1String("Formats") && key == QLatin1String("LANG"));
    }
    if (file == QLatin1String("mime") && section == QLatin1String("Default Applications"))
        return kMimeTypes.contains(key);
    if (file == QLatin1String("mako") && section.isEmpty())
        return key == QLatin1String("default-timeout") || key == QLatin1String("anchor");
    if (file == QLatin1String("lock") && section.isEmpty())
        return key == QLatin1String("idle_minutes");
    if (isAutostart(file) && section == kDesktopEntry && key == QLatin1String("Hidden")) {
        const QString name = autostartName(file);
        for (const QVariant &e : m_catalog.autostart()) {
            if (e.toMap().value(QStringLiteral("id")).toString() == name)
                return true;
        }
    }
    return false;
}

QString Backend::validate(const QString &file, const QString &section, const QString &key, const QString &value) const
{
    if (!knownSetting(file, section, key))
        return tr("This is not a setting this app manages.");
    if (value.contains(QLatin1Char('\n')) || value.contains(QLatin1Char('\r')))
        return tr("A value cannot contain a line break.");

    if (file == QLatin1String("bar")) {
        if (key == QLatin1String("labels") || key == QLatin1String("week_starts_sunday"))
            return isBool(value) ? QString() : tr("Must be on or off.");
        return value.toUtf8().size() <= kBarValueMax ? QString() : tr("Too long (the bar reads at most %1 characters).").arg(kBarValueMax);
    }
    if (file == QLatin1String("brand")) {
        if (kBrandColors.contains(key)) {
            static const QRegularExpression hex(QStringLiteral("^#[0-9a-fA-F]{6}$"));
            return hex.match(value).hasMatch() ? QString() : tr("Use a color like #1e2a3a.");
        }
        if (value.isEmpty())
            return QString();
        const QFileInfo fi(value);
        return fi.isFile() && fi.isReadable() ? QString() : tr("This file does not exist.");
    }
    if (file == QLatin1String("kwin")) {
        if (key == QLatin1String("ButtonsOnRight")) {
            static const QRegularExpression buttons(QStringLiteral("^[MSHIAXFBLR_]*$"));
            return buttons.match(value).hasMatch() ? QString() : tr("Unknown window button.");
        }
        if (key == QLatin1String("BorderSize"))
            return kBorderSizes.contains(value) ? QString() : tr("Unknown border size.");
        if (key == QLatin1String("FocusPolicy"))
            return kFocusPolicies.contains(value) ? QString() : tr("Unknown focus policy.");
        if (key == QLatin1String("Number"))
            return inRange(value, 1, 20) ? QString() : tr("Choose between 1 and 20 desktops.");
        return isBool(value) ? QString() : tr("Must be on or off.");
    }
    if (file == QLatin1String("kbd")) {
        if (key == QLatin1String("Use"))
            return isBool(value) ? QString() : tr("Must be on or off.");
        if (key == QLatin1String("Options"))
            return kLayoutSwitchers.contains(value) ? QString() : tr("Unknown shortcut for switching layouts.");
        // LayoutList: one to four known layout codes, no repeats
        const QStringList codes = value.split(QLatin1Char(','), Qt::KeepEmptyParts);
        if (value.isEmpty() || codes.size() > 4)
            return tr("Choose between 1 and 4 layouts.");
        const QStringList known = Catalog::values(m_catalog.layouts());
        QSet<QString> seen;
        for (const QString &c : codes) {
            if (!known.contains(c))
                return tr("Unknown keyboard layout: %1.").arg(c);
            if (seen.contains(c))
                return tr("A layout can be listed once.");
            seen.insert(c);
        }
        return QString();
    }
    if (file == QLatin1String("input")) {
        if (key == QLatin1String("cursorSize"))
            return inRange(value, 16, 128) ? QString() : tr("Choose a size between 16 and 128.");
        return Catalog::values(m_catalog.cursorThemes()).contains(value) ? QString() : tr("This cursor theme is not installed.");
    }
    if (file == QLatin1String("globals")) {
        if (kFontKeys.contains(key)) {
            static const QRegularExpression font(QStringLiteral("^[^,]+,\\d{1,3}(,-?\\d+)*$"));
            return font.match(value).hasMatch() ? QString() : tr("Not a font description.");
        }
        if (key == QLatin1String("Theme"))
            return Catalog::values(m_catalog.iconThemes()).contains(value) ? QString() : tr("This icon theme is not installed.");
        if (key == QLatin1String("TerminalService"))
            return Catalog::values(m_catalog.terminals()).contains(value) ? QString() : tr("This terminal is not installed.");
        static const QRegularExpression lang(QStringLiteral("^([a-z]{2,3}(_[A-Z]{2})?(\\.UTF-8)?(@[a-z]+)?)?$"));
        return lang.match(value).hasMatch() ? QString() : tr("Not a locale name like de_DE.UTF-8.");
    }
    if (file == QLatin1String("mime")) {
        if (value.isEmpty())
            return QString();
        return Catalog::values(m_catalog.apps(key)).contains(value) ? QString() : tr("This app cannot open that kind of file.");
    }
    if (file == QLatin1String("mako")) {
        if (key == QLatin1String("anchor"))
            return kAnchors.contains(value) ? QString() : tr("Unknown screen position.");
        return inRange(value, 0, 600000) ? QString() : tr("Choose between 0 and 600 seconds.");
    }
    if (file == QLatin1String("lock"))
        return inRange(value, 0, 720) ? QString() : tr("Choose between 0 (never) and 720 minutes.");
    if (isAutostart(file))
        return isBool(value) ? QString() : tr("Must be on or off.");
    return tr("This is not a setting this app manages.");
}

// ---------------------------------------------------------------- staging
QList<Backend::Change> Backend::expand(const QString &file, const QString &section, const QString &key, const QString &value) const
{
    if (file == QLatin1String("lock")) { // the idle lock is a startup entry that carries the timeout in its command
        const QString f = QStringLiteral("autostart:") + kIdleFile;
        const int minutes = value.toInt();
        QList<Change> out;
        out << Change{f, kDesktopEntry, QStringLiteral("Type"), QStringLiteral("Application")};
        out << Change{f, kDesktopEntry, QStringLiteral("Name"), QStringLiteral("SmechDesktop Idle and Lock")};
        out << Change{f, kDesktopEntry, QStringLiteral("Exec"), idleExec(minutes > 0 ? minutes : 10)};
        out << Change{f, kDesktopEntry, QStringLiteral("TryExec"), QStringLiteral("swayidle")};
        out << Change{f, kDesktopEntry, QStringLiteral("OnlyShowIn"), QStringLiteral("SmechDesktop;")};
        out << Change{f, kDesktopEntry, QStringLiteral("Hidden"), minutes == 0 ? QStringLiteral("true") : QStringLiteral("false")};
        return out;
    }
    if (file == QLatin1String("kbd") && key == QLatin1String("LayoutList")) {
        const QString commas(value.count(QLatin1Char(',')), QLatin1Char(','));
        QList<Change> out;
        out << Change{file, section, QStringLiteral("Use"), QStringLiteral("true")};
        out << Change{file, section, key, value};
        out << Change{file, section, QStringLiteral("VariantList"), commas}; // no variants, one empty slot per layout
        out << Change{file, section, QStringLiteral("DisplayNames"), commas};
        return out;
    }
    if (file == QLatin1String("kbd") && key == QLatin1String("Options")) {
        QList<Change> out;
        out << Change{file, section, key, value};
        out << Change{file, section, QStringLiteral("ResetOldOptions"), QStringLiteral("true")};
        return out;
    }
    if (file == QLatin1String("globals") && key == QLatin1String("TerminalService")) {
        QList<Change> out;
        out << Change{file, section, key, value};
        out << Change{file, section, QStringLiteral("TerminalApplication"), m_catalog.desktopExec(value)};
        return out;
    }
    if (isAutostart(file)) {
        Change c{file, section, key, value};
        c.enable = (value == QLatin1String("false"));
        return {c};
    }
    return {Change{file, section, key, value}};
}

QString Backend::stage(const QString &file, const QString &section, const QString &key, const QString &value)
{
    const QString err = validate(file, section, key, value);
    if (!err.isEmpty())
        return err;
    const QString id = idOf(file, section, key);
    if (file == QLatin1String("mime") && value.isEmpty())
        return stageReset(file, section, key);
    if (read(file, section, key, file == QLatin1String("lock") || isAutostart(file) ? QStringLiteral("0") : QString()) == value
        || (isAutostart(file) && read(file, section, key, QStringLiteral("false")) == value)) {
        m_pending.remove(id); // back to what is in effect
    } else {
        m_pending.insert(id, expand(file, section, key, value));
    }
    emit pendingChanged();
    return QString();
}

QString Backend::stageReset(const QString &file, const QString &section, const QString &key)
{
    if (!knownSetting(file, section, key))
        return tr("This is not a setting this app manages.");
    Change c{file, section, key, QString()};
    if (file == QLatin1String("lock")) {
        c.file = QStringLiteral("autostart:") + kIdleFile; // the packaged entry applies again
        c.removeFile = true;
    } else if (isAutostart(file)) {
        c.removeFile = true;
    } else {
        c.reset = true;
    }
    m_pending.insert(idOf(file, section, key), {c});
    emit pendingChanged();
    return QString();
}

// ---------------------------------------------------------------- applying
void Backend::setNote(const QString &text)
{
    m_note = text;
    emit noteChanged();
}

bool Backend::processRunning(const QString &name) const
{
    return QProcess::execute(QStringLiteral("pgrep"), {QStringLiteral("-x"), name}) == 0;
}

void Backend::restartBar()
{
    QProcess::execute(QStringLiteral("pkill"), {QStringLiteral("-x"), QStringLiteral("smechbar")});
    QProcess::startDetached(QStringLiteral("smechbar"), {});
}

void Backend::restartIdle()
{
    QProcess::execute(QStringLiteral("pkill"), {QStringLiteral("-x"), QStringLiteral("swayidle")});
    const int minutes = readIdleMinutes(QStringLiteral("10")).toInt(); // what is now in effect: the user's entry or the packaged one
    if (minutes > 0)
        QProcess::startDetached(QStringLiteral("sh"), {QStringLiteral("-c"), QStringLiteral("exec ") + idleExec(minutes)});
}

void Backend::reloadKWin()
{
    QDBusMessage m = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"),
                                                    QStringLiteral("reconfigure"));
    QDBusConnection::sessionBus().send(m);
}

bool Backend::applyDesktopCount(int count)
{
    if (count < 1 || count > 20)
        return false;
    const QString service = QStringLiteral("org.kde.KWin");
    const QString path = QStringLiteral("/VirtualDesktopManager");
    const QString iface = QStringLiteral("org.kde.KWin.VirtualDesktopManager");
    QDBusInterface manager(service, path, iface, QDBusConnection::sessionBus());
    if (!manager.isValid())
        return false; // no KWin on the session bus (a test, or a session without it): the file is read at the next start
    manager.setTimeout(3000);
    int current = manager.property("count").toInt();
    while (current < count) {
        const QDBusMessage reply = manager.call(QStringLiteral("createDesktop"), static_cast<uint>(current), tr("Desktop %1").arg(current + 1));
        if (reply.type() == QDBusMessage::ErrorMessage)
            return false;
        ++current;
    }
    while (current > count) {
        // the last desktop's id comes from the manager's list of (position, id, name)
        QDBusMessage get = QDBusMessage::createMethodCall(service, path, QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
        get << iface << QStringLiteral("desktops");
        const QDBusMessage list = QDBusConnection::sessionBus().call(get, QDBus::Block, 3000);
        if (list.type() != QDBusMessage::ReplyMessage || list.arguments().isEmpty())
            return false;
        const QDBusArgument arg = list.arguments().first().value<QDBusVariant>().variant().value<QDBusArgument>();
        QString lastId;
        uint lastPosition = 0;
        arg.beginArray();
        while (!arg.atEnd()) {
            uint position = 0;
            QString id, name;
            arg.beginStructure();
            arg >> position >> id >> name;
            arg.endStructure();
            if (lastId.isEmpty() || position >= lastPosition) {
                lastId = id;
                lastPosition = position;
            }
        }
        arg.endArray();
        if (lastId.isEmpty())
            return false;
        const QDBusMessage reply = manager.call(QStringLiteral("removeDesktop"), lastId);
        if (reply.type() == QDBusMessage::ErrorMessage)
            return false;
        --current;
    }
    return true;
}

QDBusMessage Backend::configChangedMessage(const QString &configName, const QMap<QString, QStringList> &changes)
{
    QDBusMessage message = QDBusMessage::createSignal(QLatin1Char('/') + configName, QStringLiteral("org.kde.kconfig.notify"), QStringLiteral("ConfigChanged"));
    QDBusArgument arg;
    arg.beginMap(QMetaType::fromType<QString>(), QMetaType::fromType<QByteArrayList>());
    for (auto it = changes.cbegin(); it != changes.cend(); ++it) {
        QByteArrayList keys;
        for (const QString &k : it.value())
            keys << k.toUtf8();
        arg.beginMapEntry();
        arg << it.key();
        arg << keys;
        arg.endMapEntry();
    }
    arg.endMap();
    message << QVariant::fromValue(arg);
    return message;
}

QString Backend::apply()
{
    if (m_pending.isEmpty())
        return QString();

    // Group the staged changes by file, in the order they were staged.
    QStringList order;
    QMap<QString, QList<Change>> byFile;
    for (const QList<Change> &list : std::as_const(m_pending)) {
        for (const Change &c : list) {
            if (!byFile.contains(c.file))
                order << c.file;
            byFile[c.file] << c;
        }
    }

    QSet<QString> touched;
    QStringList written;
    // KDE config files whose watchers (KWin, Qt apps) have to be told: file id -> name on disk
    const QMap<QString, QString> kdeFiles{{QStringLiteral("kwin"), QStringLiteral("kwinrc")},      {QStringLiteral("kbd"), QStringLiteral("kxkbrc")},
                                         {QStringLiteral("input"), QStringLiteral("kcminputrc")}, {QStringLiteral("globals"), QStringLiteral("kdeglobals")}};
    QMap<QString, QMap<QString, QStringList>> changedKeys; // config name -> group -> keys
    for (const QString &file : std::as_const(order)) {
        const QString path = userPath(file);
        if (path.isEmpty())
            return tr("Cannot find where %1 is stored.").arg(file);
        const QList<Change> &changes = byFile.value(file);

        const bool removing = std::any_of(changes.begin(), changes.end(), [](const Change &c) { return c.removeFile; });
        if (removing) {
            QFile::remove(path);
            touched.insert(file);
            continue;
        }
        // mako reads exactly one file: a user file would replace the packaged one, so start it from a copy.
        if (file == QLatin1String("mako") && !QFileInfo::exists(path)) {
            for (const QString &d : packagedDirs()) {
                const QString src = packagedPath(file, d);
                if (QFileInfo::exists(src)) {
                    QDir().mkpath(QFileInfo(path).absolutePath());
                    QFile::copy(src, path);
                    break;
                }
            }
        }
        ConfigFile cf(path);
        if (!cf.load())
            return tr("Cannot read %1.").arg(path);
        for (const Change &c : changes) {
            if (kdeFiles.contains(file))
                changedKeys[kdeFiles.value(file)][c.section] << c.key;
            if (c.reset) {
                cf.remove(c.section, c.key);
            } else if (c.enable && isAutostart(file) && !cf.contains(c.section, QStringLiteral("Exec"))) {
                // an override that only hides the entry: removing it brings the packaged entry back
                QFile::remove(path);
                cf.load();
            } else {
                cf.setValue(c.section, c.key, c.value);
            if (c.file == QLatin1String("brand"))
                cf.remove(QString(), c.key); // a line above [Branding] would be read first and hide this change
            // one picture for everything ends a slideshow and the screens' own pictures
            if (c.key == QLatin1String("Wallpaper") && c.file == QLatin1String("brand")) {
                cf.remove(c.section, QStringLiteral("WallpaperSlideshow"));
                const auto screens = QGuiApplication::screens();
                for (const QScreen *screen : screens)
                    cf.remove(c.section, QStringLiteral("Wallpaper.") + screen->name());
            }
            }
        }
        QString err;
        if (QFileInfo::exists(path) || cf.isDirty()) {
            if (!cf.save(&err))
                return err;
        }
        touched.insert(file);
        written << path;
    }

    QStringList notes;
    if ((touched.contains(QStringLiteral("bar")) || touched.contains(QStringLiteral("brand")) || touched.contains(QStringLiteral("mime"))) && processRunning(QStringLiteral("smechbar"))) {
        restartBar();
        notes << tr("The taskbar was restarted.");
    }
    for (auto it = changedKeys.cbegin(); it != changedKeys.cend(); ++it)
        QDBusConnection::sessionBus().send(configChangedMessage(it.key(), it.value()));
    if (touched.contains(QStringLiteral("kwin")) || touched.contains(QStringLiteral("input"))) {
        reloadKWin();
        notes << tr("Window and input settings were reloaded.");
        for (const Change &c : byFile.value(QStringLiteral("kwin"))) {
            if (c.section == QLatin1String("Desktops") && c.key == QLatin1String("Number") && !c.reset)
                notes << (applyDesktopCount(c.value.toInt()) ? tr("The number of virtual desktops was changed.") : tr("The number of virtual desktops applies at your next login."));
        }
    }
    if (touched.contains(QStringLiteral("kbd")))
        notes << tr("Keyboard layouts were reloaded.");
    if (touched.contains(QStringLiteral("autostart:") + kIdleFile)) {
        restartIdle();
        notes << tr("The screen lock timer was restarted.");
    }
    if (touched.contains(QStringLiteral("mako"))) {
        QProcess::execute(QStringLiteral("makoctl"), {QStringLiteral("reload")});
        notes << tr("Notification settings were reloaded.");
    }
    if (touched.contains(QStringLiteral("globals")))
        notes << tr("Fonts, icons and formats apply to apps you open from now on.");
    for (const QString &t : std::as_const(touched)) {
        if (isAutostart(t) && t != QStringLiteral("autostart:") + kIdleFile) {
            notes << tr("Startup changes apply at your next login.");
            break;
        }
    }
    m_pending.clear();
    emit pendingChanged();
    setNote(notes.isEmpty() ? tr("Saved.") : notes.join(QLatin1Char(' ')));
    emit reloaded();
    return QString();
}

void Backend::discard()
{
    m_pending.clear();
    emit pendingChanged();
    emit reloaded();
}
