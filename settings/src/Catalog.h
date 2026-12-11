// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>

// The lists the settings pages choose from: keyboard layouts, cursor and icon themes, applications that can open a type,
// startup entries, fonts, locales.  Everything is read below a root directory (so the tests can use a fixture tree; the
// real program uses "/"), plus the user's own data and config directories from the XDG environment.
// A list entry is { value, name }; value is what is stored in a file, name is what the user reads.
class Catalog : public QObject
{
    Q_OBJECT

public:
    explicit Catalog(const QString &root = QStringLiteral("/"), QObject *parent = nullptr);

    Q_INVOKABLE QVariantList layouts() const;
    Q_INVOKABLE QVariantList cursorThemes() const;
    Q_INVOKABLE QVariantList iconThemes() const;
    Q_INVOKABLE QVariantList apps(const QString &mimeType) const;
    Q_INVOKABLE QVariantList terminals() const;
    Q_INVOKABLE QVariantList locales() const;
    // [ { id, name, comment, enabled } ] of the autostart entries that apply to SmechDesktop
    Q_INVOKABLE QVariantList autostart() const;
    Q_INVOKABLE QStringList fontFamilies(bool fixedWidthOnly) const;

    // Helpers for validation and for composing values.
    static QStringList values(const QVariantList &list);
    QString desktopExec(const QString &desktopId) const; // the command of an application, field codes removed

    bool isReal() const { return m_root.isEmpty(); }

private:
    QStringList dataDirs(const QString &sub) const;
    QStringList autostartDirs() const; // highest priority first
    struct Desktop
    {
        QString id, name, comment, exec;
        QStringList mime, categories, onlyShowIn, notShowIn;
        bool noDisplay = false, hidden = false;
        bool valid = false;
    };
    static Desktop parseDesktop(const QString &path);
    QList<Desktop> applications() const;

    QString m_root;
};
