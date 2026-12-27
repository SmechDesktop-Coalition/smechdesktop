// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QDBusInterface>
#include <QObject>
#include <QVariantList>

// The global shortcuts, read and changed through kglobalacceld (never through its file, which it rewrites).
// Changes take effect at once.
class Shortcuts : public QObject
{
    Q_OBJECT

public:
    explicit Shortcuts(QObject *parent = nullptr);

    // Maps with "id" (kglobalacceld's action id), "group", "name" and "keys" (empty when unassigned).
    Q_INVOKABLE QVariantList list();
    // The pressed key as a shortcut code; 0 for a lone modifier or a letter typed without one.
    Q_INVOKABLE static int code(int key, int modifiers);
    // Returns an error message, or an empty string.  A code of 0 removes the shortcut.
    Q_INVOKABLE QString assign(const QStringList &id, int code);
    Q_INVOKABLE QString restoreDefault(const QStringList &id);

private:
    QDBusInterface m_daemon;
};
