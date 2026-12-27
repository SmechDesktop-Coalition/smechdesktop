// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Shortcuts.h"

#include <QTest>

class TstShortcuts : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void onlyUsableKeysBecomeShortcuts()
    {
        QCOMPARE(Shortcuts::code(Qt::Key_A, 0), 0);
        QCOMPARE(Shortcuts::code(Qt::Key_A, Qt::ShiftModifier), 0);
        QCOMPARE(Shortcuts::code(Qt::Key_Return, 0), 0);
        QCOMPARE(Shortcuts::code(Qt::Key_Meta, Qt::MetaModifier), 0);
        QCOMPARE(Shortcuts::code(Qt::Key_A, Qt::MetaModifier), int(Qt::MetaModifier) | int(Qt::Key_A));
        QCOMPARE(Shortcuts::code(Qt::Key_F5, 0), int(Qt::Key_F5));
        QCOMPARE(Shortcuts::code(Qt::Key_Print, 0), int(Qt::Key_Print));
    }

    // Needs a kglobalacceld of its own (tests/ui-shortcuts.sh starts one); never touches the user's.
    void changesReachTheDaemon()
    {
        if (!qEnvironmentVariableIsSet("SMECHDESKTOP_TEST_DAEMON"))
            QSKIP("no private kglobalacceld");
        Shortcuts shortcuts;
        const auto find = [&](const QString &name) {
            const QVariantList all = shortcuts.list();
            for (const QVariant &v : all)
                if (v.toMap().value("id").toStringList().value(1) == name)
                    return v.toMap();
            return QVariantMap();
        };
        const QStringList close = find("Window Close").value("id").toStringList();
        QCOMPARE(close.size(), 4);
        const int free = int(Qt::MetaModifier) | int(Qt::Key_Q);
        QCOMPARE(shortcuts.assign(close, free), QString());
        QCOMPARE(find("Window Close").value("keys").toString(), QStringLiteral("Meta+Q"));
        const QStringList overview = find("Overview").value("id").toStringList();
        QVERIFY(shortcuts.assign(overview, free).contains("already used"));
        QCOMPARE(shortcuts.assign(close, 0), QString());
        QCOMPARE(find("Window Close").value("keys").toString(), QString());
        QCOMPARE(shortcuts.restoreDefault(close), QString());
        QCOMPARE(find("Window Close").value("keys").toString(), QStringLiteral("Alt+F4"));
    }
};

QTEST_MAIN(TstShortcuts)
#include "tst_shortcuts.moc"
