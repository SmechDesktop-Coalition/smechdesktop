// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Catalog.h"

#include "ConfigFile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QVariantMap>
#include <algorithm>

namespace
{
QVariantMap entry(const QString &value, const QString &name)
{
    return {{QStringLiteral("value"), value}, {QStringLiteral("name"), name}};
}
void sortByName(QVariantList &list)
{
    std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("name")).toString().compare(b.toMap().value(QStringLiteral("name")).toString(), Qt::CaseInsensitive) < 0;
    });
}
QStringList splitList(const QString &s)
{
    QStringList out;
    for (const QString &p : s.split(QLatin1Char(';'), Qt::SkipEmptyParts))
        out << p.trimmed();
    return out;
}
} // namespace

Catalog::Catalog(const QString &root, QObject *parent)
    : QObject(parent)
    , m_root(root.endsWith(QLatin1Char('/')) ? root.chopped(1) : root)
{
}

QStringList Catalog::values(const QVariantList &list)
{
    QStringList out;
    for (const QVariant &v : list)
        out << v.toMap().value(QStringLiteral("value")).toString();
    return out;
}

QStringList Catalog::dataDirs(const QString &sub) const
{
    QStringList dirs;
    dirs << QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QLatin1Char('/') + sub;
    dirs << m_root + QStringLiteral("/usr/local/share/") + sub << m_root + QStringLiteral("/usr/share/") + sub;
    dirs.removeDuplicates();
    return dirs;
}

QStringList Catalog::autostartDirs() const
{
    QStringList dirs;
    dirs << QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + QStringLiteral("/autostart");
    for (const QString &d : QString::fromLocal8Bit(qgetenv("XDG_CONFIG_DIRS")).split(QLatin1Char(':'), Qt::SkipEmptyParts))
        dirs << d + QStringLiteral("/autostart");
    dirs << m_root + QStringLiteral("/usr/share/smechdesktop/xdg/autostart") << m_root + QStringLiteral("/etc/xdg/autostart");
    dirs.removeDuplicates();
    return dirs;
}

// ---------------------------------------------------------------- keyboard layouts
QVariantList Catalog::layouts() const
{
    QVariantList out;
    QFile f(m_root + QStringLiteral("/usr/share/X11/xkb/rules/evdev.lst"));
    if (!f.open(QIODevice::ReadOnly))
        return out;
    bool in = false;
    for (const QString &raw : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
        if (raw.startsWith(QLatin1Char('!'))) {
            in = raw.trimmed() == QLatin1String("! layout");
            continue;
        }
        if (!in)
            continue;
        const QString line = raw.trimmed();
        const int sp = line.indexOf(QRegularExpression(QStringLiteral("\\s")));
        if (line.isEmpty() || sp <= 0)
            continue;
        if (line.left(sp) == QLatin1String("custom")) // "A user-defined custom Layout": a placeholder, not a layout to switch to
            continue;
        out << entry(line.left(sp), line.mid(sp).simplified());
    }
    sortByName(out);
    return out;
}

// ---------------------------------------------------------------- themes
static QVariantList themesIn(const QStringList &dirs, bool cursors)
{
    QVariantList out;
    QSet<QString> seen;
    for (const QString &d : dirs) {
        const QDir base(d);
        for (const QString &name : base.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name)) {
            if (seen.contains(name))
                continue;
            const QString theme = base.filePath(name);
            const bool hasCursors = QFileInfo(theme + QStringLiteral("/cursors")).isDir();
            ConfigFile idx(theme + QStringLiteral("/index.theme"));
            idx.load();
            const bool hasIndex = QFileInfo::exists(theme + QStringLiteral("/index.theme"));
            const bool hasIcons = hasIndex && idx.contains(QStringLiteral("Icon Theme"), QStringLiteral("Directories"));
            const bool hidden = idx.value(QStringLiteral("Icon Theme"), QStringLiteral("Hidden")) == QLatin1String("true");
            if (hidden || (cursors ? !hasCursors : !hasIcons))
                continue;
            seen.insert(name);
            const QString pretty = idx.value(QStringLiteral("Icon Theme"), QStringLiteral("Name"));
            out << entry(name, pretty.isEmpty() ? name : pretty);
        }
    }
    sortByName(out);
    return out;
}

QVariantList Catalog::cursorThemes() const
{
    return themesIn(dataDirs(QStringLiteral("icons")) << QDir::homePath() + QStringLiteral("/.icons"), true);
}

QVariantList Catalog::iconThemes() const
{
    return themesIn(dataDirs(QStringLiteral("icons")) << QDir::homePath() + QStringLiteral("/.icons"), false);
}

// ---------------------------------------------------------------- applications
Catalog::Desktop Catalog::parseDesktop(const QString &path)
{
    Desktop d;
    ConfigFile f(path);
    if (!f.load() || !f.contains(QStringLiteral("Desktop Entry"), QStringLiteral("Name")))
        return d;
    const QString s = QStringLiteral("Desktop Entry");
    if (f.value(s, QStringLiteral("Type")) != QLatin1String("Application"))
        return d;
    d.id = QFileInfo(path).fileName();
    d.name = f.value(s, QStringLiteral("Name"));
    d.comment = f.value(s, QStringLiteral("Comment"));
    d.exec = f.value(s, QStringLiteral("Exec"));
    d.mime = splitList(f.value(s, QStringLiteral("MimeType")));
    d.categories = splitList(f.value(s, QStringLiteral("Categories")));
    d.onlyShowIn = splitList(f.value(s, QStringLiteral("OnlyShowIn")));
    d.notShowIn = splitList(f.value(s, QStringLiteral("NotShowIn")));
    d.noDisplay = f.value(s, QStringLiteral("NoDisplay")) == QLatin1String("true");
    d.hidden = f.value(s, QStringLiteral("Hidden")) == QLatin1String("true");
    d.valid = true;
    return d;
}

QList<Catalog::Desktop> Catalog::applications() const
{
    QList<Desktop> out;
    QSet<QString> seen;
    for (const QString &dir : dataDirs(QStringLiteral("applications"))) {
        for (const QString &file : QDir(dir).entryList({QStringLiteral("*.desktop")}, QDir::Files, QDir::Name)) {
            if (seen.contains(file))
                continue;
            const Desktop d = parseDesktop(dir + QLatin1Char('/') + file);
            seen.insert(file); // an earlier directory hides a later one even if it hides the entry
            if (d.valid && !d.noDisplay && !d.hidden)
                out << d;
        }
    }
    return out;
}

QVariantList Catalog::apps(const QString &mimeType) const
{
    QVariantList out;
    for (const Desktop &d : applications()) {
        if (d.mime.contains(mimeType))
            out << entry(d.id, d.name);
    }
    sortByName(out);
    return out;
}

QVariantList Catalog::terminals() const
{
    QVariantList out;
    for (const Desktop &d : applications()) {
        if (d.categories.contains(QStringLiteral("TerminalEmulator")))
            out << entry(d.id, d.name);
    }
    sortByName(out);
    return out;
}

QString Catalog::desktopExec(const QString &desktopId) const
{
    for (const Desktop &d : applications()) {
        if (d.id == desktopId) {
            QString e = d.exec;
            e.remove(QRegularExpression(QStringLiteral("\\s*%[a-zA-Z]")));
            return e.simplified().section(QLatin1Char(' '), 0, 0);
        }
    }
    return QString();
}

// ---------------------------------------------------------------- locales, fonts
QVariantList Catalog::locales() const
{
    QVariantList out;
    if (!isReal())
        return out;
    QProcess p;
    p.start(QStringLiteral("locale"), {QStringLiteral("-a")});
    if (!p.waitForFinished(3000) || p.exitCode() != 0)
        return out;
    QSet<QString> seen;
    for (QString l : QString::fromUtf8(p.readAllStandardOutput()).split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
        l = l.trimmed();
        if (l == QLatin1String("C") || l == QLatin1String("POSIX"))
            continue;
        l.replace(QRegularExpression(QStringLiteral("\\.(utf8|UTF8)$")), QStringLiteral(".UTF-8"));
        if (!l.endsWith(QLatin1String(".UTF-8")) || seen.contains(l))
            continue;
        seen.insert(l);
        out << entry(l, l);
    }
    sortByName(out);
    return out;
}

QStringList Catalog::fontFamilies(bool fixedWidthOnly) const
{
    QStringList out;
    for (const QString &f : QFontDatabase::families()) {
        if (!fixedWidthOnly || QFontDatabase::isFixedPitch(f))
            out << f;
    }
    return out;
}

// ---------------------------------------------------------------- startup entries
QVariantList Catalog::autostart() const
{
    QVariantList out;
    QSet<QString> seen;
    // Highest priority first: the first directory that has a file of that name decides.
    for (const QString &dir : autostartDirs()) {
        for (const QString &file : QDir(dir).entryList({QStringLiteral("*.desktop")}, QDir::Files, QDir::Name)) {
            if (seen.contains(file))
                continue;
            seen.insert(file);
            const Desktop d = parseDesktop(dir + QLatin1Char('/') + file);
            ConfigFile raw(dir + QLatin1Char('/') + file);
            raw.load();
            const bool hidden = raw.value(QStringLiteral("Desktop Entry"), QStringLiteral("Hidden")) == QLatin1String("true");
            if (!d.valid) {
                // an override that only carries Hidden=true has no Name: describe it by the entry it overrides
                continue;
            }
            const bool applies = (d.onlyShowIn.isEmpty() || d.onlyShowIn.contains(QStringLiteral("SmechDesktop"))) && !d.notShowIn.contains(QStringLiteral("SmechDesktop"));
            if (!applies)
                continue;
            QVariantMap m;
            m.insert(QStringLiteral("id"), file);
            m.insert(QStringLiteral("name"), d.name);
            m.insert(QStringLiteral("comment"), d.comment);
            m.insert(QStringLiteral("enabled"), !hidden);
            out << m;
        }
    }
    // overrides without a Name (Hidden=true only) hide a packaged entry: mark those as disabled
    for (const QString &dir : autostartDirs().mid(0, 1)) {
        for (const QString &file : QDir(dir).entryList({QStringLiteral("*.desktop")}, QDir::Files)) {
            ConfigFile raw(dir + QLatin1Char('/') + file);
            raw.load();
            if (raw.contains(QStringLiteral("Desktop Entry"), QStringLiteral("Name")))
                continue;
            const bool hidden = raw.value(QStringLiteral("Desktop Entry"), QStringLiteral("Hidden")) == QLatin1String("true");
            // find the packaged entry of the same name
            for (const QString &pdir : autostartDirs().mid(1)) {
                const Desktop d = parseDesktop(pdir + QLatin1Char('/') + file);
                if (!d.valid)
                    continue;
                const bool applies = (d.onlyShowIn.isEmpty() || d.onlyShowIn.contains(QStringLiteral("SmechDesktop"))) && !d.notShowIn.contains(QStringLiteral("SmechDesktop"));
                if (applies) {
                    QVariantMap m;
                    m.insert(QStringLiteral("id"), file);
                    m.insert(QStringLiteral("name"), d.name);
                    m.insert(QStringLiteral("comment"), d.comment);
                    m.insert(QStringLiteral("enabled"), !hidden);
                    out << m;
                }
                break;
            }
        }
    }
    sortByName(out);
    return out;
}
