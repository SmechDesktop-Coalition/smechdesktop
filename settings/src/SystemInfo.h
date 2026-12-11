// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QObject>
#include <QString>
#include <QVariantList>

// Read-only facts about the machine and the session, for the "System" page.  Everything is read from /etc, /proc and /sys
// below a root directory, so the tests can point it at a fixture tree; the real program uses "/".
class SystemInfo : public QObject
{
    Q_OBJECT

public:
    explicit SystemInfo(const QString &root = QStringLiteral("/"), QObject *parent = nullptr);

    // [ { title, rows: [ { label, value } ] } ]
    Q_INVOKABLE QVariantList sections() const;
    // The same, as plain text for pasting into a bug report.
    Q_INVOKABLE QString asText() const;
    Q_INVOKABLE void copyToClipboard() const;

    // "7.6 GiB", "512 MiB"
    static QString humanBytes(qint64 bytes);
    // "3 days, 4 hours", "12 minutes"
    static QString humanDuration(qint64 seconds);

private:
    QString readFile(const QString &path) const;
    QString osValue(const QString &key) const;
    QString cpuModel(int *threads) const;
    qint64 memKiB(const QString &key) const;
    QStringList graphicsDrivers() const;
    static QString packageVersion(const QString &package);

    QString m_root;
};
