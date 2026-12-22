// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "DesktopModel.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

class TstIcons : public QObject
{
    Q_OBJECT
    QTemporaryDir m_tmp;
    QString dir() const { return m_tmp.path() + "/Desktop"; }
    QString layout() const { return m_tmp.path() + "/config/layout.json"; }

    static void put(const QString &path, const QByteArray &text = "x")
    {
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }
    static QVariant value(const DesktopModel &m, const QString &name, DesktopModel::Role role)
    {
        for (int i = 0; i < m.rowCount(); ++i)
            if (m.index(i).data(DesktopModel::NameRole).toString() == name)
                return m.index(i).data(role);
        return {};
    }
    static QPoint cell(const DesktopModel &m, const QString &name)
    {
        return QPoint(value(m, name, DesktopModel::ColumnRole).toInt(), value(m, name, DesktopModel::RowRole).toInt());
    }

private Q_SLOTS:
    void init()
    {
        QDir(dir()).removeRecursively();
        QFile::remove(layout());
        QDir().mkpath(dir());
    }

    void fillsColumnsAndRemembersMoves()
    {
        put(dir() + "/a.txt");
        put(dir() + "/b.txt");
        DesktopModel m(dir(), layout());
        m.setRows(2);
        QCOMPARE(m.rowCount(), 3); // Home, a, b
        QCOMPARE(cell(m, DesktopModel::kHome), QPoint(0, 0));
        QCOMPARE(cell(m, "a.txt"), QPoint(0, 1));
        QCOMPARE(cell(m, "b.txt"), QPoint(1, 0));
        QVERIFY(!m.move("b.txt", 0, 0)); // taken
        QVERIFY(!m.move("b.txt", 0, 5)); // off screen
        QVERIFY(m.move("b.txt", 3, 1));
        DesktopModel again(dir(), layout());
        again.setRows(2);
        QCOMPARE(cell(again, "b.txt"), QPoint(3, 1));
    }

    void renameKeepsTheCellAndRefusesBadNames()
    {
        put(dir() + "/a.txt");
        put(dir() + "/taken.txt");
        DesktopModel m(dir(), layout());
        QVERIFY(m.move("a.txt", 2, 2));
        QVERIFY(!m.rename("a.txt", "../a.txt"));
        QVERIFY(!m.rename("a.txt", "taken.txt"));
        QVERIFY(!m.rename("a.txt", ".."));
        QVERIFY(!m.rename(DesktopModel::kHome, "x"));
        QVERIFY(m.rename("a.txt", "new.txt"));
        QVERIFY(QFile::exists(dir() + "/new.txt"));
        QCOMPARE(cell(m, "new.txt"), QPoint(2, 2));
    }

    void trashMovesFilesButNeverHome()
    {
        // Qt picks the trash by comparing the file's filesystem with home's, as on a real ~/Desktop.
        qputenv("HOME", m_tmp.path().toUtf8());
        qputenv("XDG_DATA_HOME", (m_tmp.path() + "/data").toUtf8());
        put(dir() + "/gone.txt");
        DesktopModel m(dir(), layout());
        QCOMPARE(m.trash({"gone.txt", DesktopModel::kHome}), 1);
        QVERIFY(!QFile::exists(dir() + "/gone.txt"));
        QCOMPARE(m.rowCount(), 1);
    }

    void aLauncherIsOnlyTrustedWhenExecutable()
    {
        put(dir() + "/evil.desktop", "[Desktop Entry]\nType=Application\nName=My Documents\nIcon=folder\nExec=false\n");
        DesktopModel m(dir(), layout());
        QVERIFY(value(m, "evil.desktop", DesktopModel::UntrustedRole).toBool());
        QCOMPARE(value(m, "evil.desktop", DesktopModel::LabelRole).toString(), QString("evil.desktop"));
        QVERIFY(!m.open("evil.desktop"));
        QVERIFY(m.allowLaunching("evil.desktop"));
        QVERIFY(!value(m, "evil.desktop", DesktopModel::UntrustedRole).toBool());
        QCOMPARE(value(m, "evil.desktop", DesktopModel::LabelRole).toString(), QString("My Documents"));
    }
};

QTEST_GUILESS_MAIN(TstIcons)
#include "tst_icons.moc"
