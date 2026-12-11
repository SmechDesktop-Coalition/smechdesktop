// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>

// The settings logic behind the QML pages.  A setting is addressed by (file, section, key):
//   file "bar"    ~/.config/smechbar/smechbar.conf            (no sections)
//   file "brand"  ~/.config/smechdesktop-branding.conf        (section "Branding")
//   file "kwin"   ~/.config/kwinrc
// Only the settings listed in validate() can be staged; nothing else can be written.  Values are read from the user's
// file first, then from the packaged defaults.
class Backend : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int pendingCount READ pendingCount NOTIFY pendingChanged)
    Q_PROPERTY(QString note READ note NOTIFY noteChanged)

public:
    explicit Backend(QObject *parent = nullptr);

    int pendingCount() const { return m_pending.size(); }
    QString note() const { return m_note; }

    // Read the current value: user file, then the packaged files, then the default.
    Q_INVOKABLE QString read(const QString &file, const QString &section, const QString &key, const QString &fallback = QString()) const;

    // Empty string when the value is acceptable, otherwise a short message for the user.
    Q_INVOKABLE QString validate(const QString &file, const QString &section, const QString &key, const QString &value) const;

    // Stage a change (nothing is written yet).  Returns the validation message, empty when staged.
    Q_INVOKABLE QString stage(const QString &file, const QString &section, const QString &key, const QString &value);
    // Stage the removal of the key from the user's file, so the packaged default applies again.
    Q_INVOKABLE QString stageReset(const QString &file, const QString &section, const QString &key);

    // Write every staged change.  Returns an error message, empty on success.  Then restarts the bar or reloads KWin
    // if the changed files need it.
    Q_INVOKABLE QString apply();
    Q_INVOKABLE void discard();

    // Where each file lives (the user's file).
    QString userPath(const QString &file) const;

signals:
    void pendingChanged();
    void noteChanged();
    void reloaded(); // pages must read their values again

private:
    struct Change
    {
        QString file, section, key, value;
        bool reset = false;
    };
    static QString idOf(const QString &file, const QString &section, const QString &key);
    QStringList packagedDirs() const;
    QString packagedPath(const QString &file, const QString &dir) const;
    void setNote(const QString &text);
    bool barIsRunning() const;
    void restartBar();
    void reloadKWin();

    QMap<QString, Change> m_pending;
    QString m_note;
};
