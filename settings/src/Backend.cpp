// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Backend.h"

#include "ConfigFile.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QScopeGuard>
#include <QSet>
#include <QStandardPaths>

namespace
{
const QStringList kBorderSizes = {QStringLiteral("None"),   QStringLiteral("NoSides"), QStringLiteral("Tiny"),     QStringLiteral("Normal"),
                                  QStringLiteral("Large"),  QStringLiteral("VeryLarge"), QStringLiteral("Huge"), QStringLiteral("VeryHuge"),
                                  QStringLiteral("Oversized")};
const QStringList kFocusPolicies = {QStringLiteral("ClickToFocus"), QStringLiteral("FocusFollowsMouse"), QStringLiteral("FocusUnderMouse"),
                                    QStringLiteral("FocusStrictlyUnderMouse")};
const QSet<QString> kBrandColors = {QStringLiteral("BackgroundColor"), QStringLiteral("SurfaceColor"), QStringLiteral("AccentColor"),
                                    QStringLiteral("TextColor")};

// SmechBar reads smechbar.conf with a 256-byte value buffer, so longer values would be cut off there.
constexpr int kBarValueMax = 250;

bool isBool(const QString &v)
{
    return v == QLatin1String("true") || v == QLatin1String("false");
}
} // namespace

Backend::Backend(QObject *parent)
    : QObject(parent)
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
    return QString();
}

QStringList Backend::packagedDirs() const
{
    QStringList dirs = QString::fromLocal8Bit(qgetenv("XDG_CONFIG_DIRS")).split(QLatin1Char(':'), Qt::SkipEmptyParts);
    dirs << QStringLiteral("/usr/share/smechdesktop/xdg") << QStringLiteral("/etc/xdg");
    dirs.removeDuplicates();
    return dirs;
}

QString Backend::packagedPath(const QString &file, const QString &dir) const
{
    if (file == QLatin1String("brand"))
        return dir + QStringLiteral("/smechdesktop-branding.conf");
    if (file == QLatin1String("kwin"))
        return dir + QStringLiteral("/kwinrc");
    return QString(); // smechbar.conf has no packaged file
}

QString Backend::read(const QString &file, const QString &section, const QString &key, const QString &fallback) const
{
    const QString user = userPath(file);
    if (user.isEmpty())
        return fallback;
    ConfigFile uf(user);
    uf.load();
    if (uf.contains(section, key))
        return uf.value(section, key);
    for (const QString &dir : packagedDirs()) {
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

QString Backend::validate(const QString &file, const QString &section, const QString &key, const QString &value) const
{
    if (value.contains(QLatin1Char('\n')) || value.contains(QLatin1Char('\r')))
        return tr("A value cannot contain a line break.");

    if (file == QLatin1String("bar") && section.isEmpty()) {
        if (key == QLatin1String("labels") || key == QLatin1String("week_starts_sunday"))
            return isBool(value) ? QString() : tr("Must be on or off.");
        if (key == QLatin1String("pinned") || key == QLatin1String("network_command"))
            return value.toUtf8().size() <= kBarValueMax ? QString() : tr("Too long (the bar reads at most %1 characters).").arg(kBarValueMax);
    }
    if (file == QLatin1String("brand") && section == QLatin1String("Branding")) {
        if (kBrandColors.contains(key)) {
            static const QRegularExpression hex(QStringLiteral("^#[0-9a-fA-F]{6}$"));
            return hex.match(value).hasMatch() ? QString() : tr("Use a color like #1e2a3a.");
        }
        if (key == QLatin1String("Wallpaper")) {
            if (value.isEmpty())
                return QString();
            const QFileInfo fi(value);
            return fi.isFile() && fi.isReadable() ? QString() : tr("This file does not exist.");
        }
    }
    if (file == QLatin1String("kwin")) {
        if (section == QLatin1String("org.kde.kdecoration2")) {
            if (key == QLatin1String("ButtonsOnRight")) {
                static const QRegularExpression buttons(QStringLiteral("^[MSHIAXFBLR_]*$"));
                return buttons.match(value).hasMatch() ? QString() : tr("Unknown window button.");
            }
            if (key == QLatin1String("BorderSize"))
                return kBorderSizes.contains(value) ? QString() : tr("Unknown border size.");
        }
        if (section == QLatin1String("Windows") && key == QLatin1String("FocusPolicy"))
            return kFocusPolicies.contains(value) ? QString() : tr("Unknown focus policy.");
        if (section == QLatin1String("Desktops") && key == QLatin1String("Number")) {
            bool ok = false;
            const int n = value.toInt(&ok);
            return ok && n >= 1 && n <= 20 ? QString() : tr("Choose between 1 and 20 desktops.");
        }
        if (section == QLatin1String("Plugins") && key == QLatin1String("blurEnabled"))
            return isBool(value) ? QString() : tr("Must be on or off.");
    }
    return tr("This is not a setting this app manages.");
}

QString Backend::stage(const QString &file, const QString &section, const QString &key, const QString &value)
{
    const QString err = validate(file, section, key, value);
    if (!err.isEmpty())
        return err;
    // A change back to what is already in effect needs no write.
    if (read(file, section, key) == value)
        m_pending.remove(idOf(file, section, key));
    else
        m_pending.insert(idOf(file, section, key), Change{file, section, key, value, false});
    emit pendingChanged();
    return QString();
}

QString Backend::stageReset(const QString &file, const QString &section, const QString &key)
{
    // Only known settings can be reset: ask validate() with a value that is valid for each kind.
    static const QStringList probes = {QStringLiteral("true"), QStringLiteral("#000000"), QStringLiteral("Normal"), QStringLiteral("ClickToFocus"),
                                       QStringLiteral("1"), QStringLiteral("IAX"), QString()};
    bool known = false;
    for (const QString &p : probes) {
        if (validate(file, section, key, p).isEmpty()) {
            known = true;
            break;
        }
    }
    if (!known)
        return tr("This is not a setting this app manages.");
    m_pending.insert(idOf(file, section, key), Change{file, section, key, QString(), true});
    emit pendingChanged();
    return QString();
}

void Backend::setNote(const QString &text)
{
    m_note = text;
    emit noteChanged();
}

bool Backend::barIsRunning() const
{
    return QProcess::execute(QStringLiteral("pgrep"), {QStringLiteral("-x"), QStringLiteral("smechbar")}) == 0;
}

void Backend::restartBar()
{
    QProcess::execute(QStringLiteral("pkill"), {QStringLiteral("-x"), QStringLiteral("smechbar")});
    QProcess::startDetached(QStringLiteral("smechbar"), {});
}

void Backend::reloadKWin()
{
    QDBusMessage m = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"),
                                                    QStringLiteral("reconfigure"));
    QDBusConnection::sessionBus().send(m);
}

QString Backend::apply()
{
    if (m_pending.isEmpty())
        return QString();

    QMap<QString, ConfigFile *> files;
    auto cleanup = qScopeGuard([&] { qDeleteAll(files); });
    for (const Change &c : std::as_const(m_pending)) {
        if (!files.contains(c.file)) {
            auto *cf = new ConfigFile(userPath(c.file));
            files.insert(c.file, cf);
            if (!cf->load())
                return tr("Cannot read %1.").arg(cf->path());
        }
        ConfigFile *cf = files.value(c.file);
        if (c.reset)
            cf->remove(c.section, c.key);
        else
            cf->setValue(c.section, c.key, c.value);
    }
    for (ConfigFile *cf : std::as_const(files)) {
        QString err;
        if (!cf->save(&err))
            return err;
    }

    QStringList notes;
    const bool barNeeded = files.contains(QStringLiteral("bar")) || files.contains(QStringLiteral("brand"));
    if (barNeeded && barIsRunning()) {
        restartBar();
        notes << tr("The taskbar was restarted.");
    }
    if (files.contains(QStringLiteral("kwin"))) {
        reloadKWin();
        notes << tr("Window settings were reloaded.");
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
