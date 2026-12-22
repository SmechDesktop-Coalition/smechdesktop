// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include "Catalog.h"

#include <QDBusMessage>
#include <QList>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>

// The settings logic behind the QML pages.  A setting is addressed by (file, section, key):
//   bar      ~/.config/smechbar/smechbar.conf            (no sections)
//   brand    ~/.config/smechdesktop-branding.conf        [Branding]
//   kwin     ~/.config/kwinrc
//   kbd      ~/.config/kxkbrc                            [Layout]
//   input    ~/.config/kcminputrc                        [Mouse]
//   globals  ~/.config/kdeglobals                        [General] [Icons] [Formats]
//   mime     ~/.config/mimeapps.list                     [Default Applications]
//   mako     ~/.config/mako/config                       (no sections)
//   autostart:NAME.desktop  ~/.config/autostart/NAME.desktop   [Desktop Entry] Hidden
//   lock     virtual: idle_minutes, stored as the startup entry smechdesktop-idle.desktop
// Only the settings listed in knownSetting() can be staged; nothing else can be written.  Values are read from the user's
// file first, then from the packaged files.  A change that needs several file edits (a layout list also needs its
// variants) is staged as one logical change.
class Backend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY pendingChanged)
    Q_PROPERTY(QString note READ note NOTIFY noteChanged)

public:
    // root: where the system's files are (the tests use a fixture tree); "/" for the real system.
    explicit Backend(const QString &root = QStringLiteral("/"), QObject *parent = nullptr);

    int pendingCount() const { return m_pending.size(); }
    QString note() const { return m_note; }

    Q_INVOKABLE QString read(const QString &file, const QString &section, const QString &key, const QString &fallback = QString()) const;
    Q_INVOKABLE QString validate(const QString &file, const QString &section, const QString &key, const QString &value) const;
    Q_INVOKABLE QString stage(const QString &file, const QString &section, const QString &key, const QString &value);
    Q_INVOKABLE QString stageReset(const QString &file, const QString &section, const QString &key);
    Q_INVOKABLE QString apply();
    Q_INVOKABLE void discard();

    QString userPath(const QString &file) const;

    // The notification KDE's own code sends after saving a config file, which running programs (KWin for the layouts and
    // the cursor, Qt apps for fonts) watch: the signal ConfigChanged of org.kde.kconfig.notify on the path "/<file name>",
    // with the changed keys of each group (a{saay}).  Public so the tests can look at the message without a session bus.
    static QDBusMessage configChangedMessage(const QString &configName, const QMap<QString, QStringList> &changes);

signals:
    void pendingChanged();
    void noteChanged();
    void reloaded();

private:
    struct Change
    {
        QString file, section, key, value;
        bool reset = false;      // remove the key
        bool removeFile = false; // remove the user's file
        bool enable = false;     // startup entry: re-enable (drop an override that only hides)
    };
    static QString idOf(const QString &file, const QString &section, const QString &key);
    bool knownSetting(const QString &file, const QString &section, const QString &key) const;
    QList<Change> expand(const QString &file, const QString &section, const QString &key, const QString &value) const;
    QStringList packagedDirs(const QString &file = QString()) const;
    QString packagedPath(const QString &file, const QString &dir) const;
    QString readIdleMinutes(const QString &fallback) const;
    static QString idleExec(int minutes);
    void setNote(const QString &text);
    bool processRunning(const QString &name) const;
    void restartBar();
    void restartIdle();
    void reloadKWin();
    // KWin reads [Desktops] Number only when it starts; running sessions are changed through its D-Bus manager.
    bool applyDesktopCount(int count);

    QString m_root;
    Catalog m_catalog;
    QMap<QString, QList<Change>> m_pending;
    QString m_note;
};
