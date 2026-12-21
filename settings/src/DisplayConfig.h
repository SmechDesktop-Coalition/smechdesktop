// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

// The monitors of the session, read and changed through `kscreen-doctor` (libkscreen), so KWin stays the one owner of
// the display configuration.  An output is a map: name, id, enabled, primary, x, y, scale, rotation (KScreen values:
// 1 none, 2 left, 4 inverted, 8 right), modeId, width, height, refresh (the current mode), modes
// [ { id, width, height, refresh } ].  The page edits a copy ("draft") that also carries place (origin, right, left,
// above, below) and anchor (the output it is placed next to); apply() resolves the positions and runs the tool once, so
// the change is atomic.  The previous configuration is kept until keep() is called, so revert() can bring it back.
class DisplayConfig : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)

public:
    // tool: path of kscreen-doctor; empty means $SMECHDESKTOP_KSCREEN_DOCTOR, else the one in PATH.
    explicit DisplayConfig(const QString &tool = QString(), QObject *parent = nullptr);

    bool available() const { return m_available; }
    QString error() const { return m_error; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE QVariantList outputs() const { return m_outputs; }
    // Applies the draft (all outputs); returns "" or an error text.  The old state is kept for revert().
    Q_INVOKABLE QString apply(const QVariantList &draft);
    Q_INVOKABLE QString revert();
    Q_INVOKABLE void keep();
    Q_INVOKABLE bool hasPrevious() const { return !m_previous.isEmpty(); }
    // The draft with x and y filled in from place and anchor (for the preview and for apply()).
    Q_INVOKABLE QVariantList resolve(const QVariantList &draft) const { return resolved(draft); }

    // Pure helpers (public for the tests).
    static QVariantList parse(const QByteArray &json, QString *error = nullptr);
    static QString validate(const QVariantList &config);
    static QStringList arguments(const QVariantList &config);
    static QVariantList resolved(const QVariantList &draft);
    static QString rotationName(int rotation);

signals:
    void changed();

private:
    QString run(const QStringList &args, QByteArray *out = nullptr) const;

    QString m_tool;
    bool m_available = false;
    QString m_error;
    QVariantList m_outputs;
    QVariantList m_previous;
};
