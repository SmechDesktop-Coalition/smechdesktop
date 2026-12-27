// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "FilesModel.h"

#include <QApplication>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

static void put(const QString &path, const QByteArray &data = "x")
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(data);
}

static QStringList names(const FilesModel &m)
{
    QStringList out;
    for (int i = 0; i < m.count(); ++i)
        out << m.nameAt(i);
    return out;
}

class TestFiles : public QObject
{
    Q_OBJECT

    QTemporaryDir *m_dir = nullptr;
    QString p(const QString &name) const { return m_dir->filePath(name); }
    void open(FilesModel &m, const QString &path, int count)
    {
        m.openUrl(QUrl::fromLocalFile(path));
        QTRY_COMPARE(m.count(), count);
    }

private slots:
    void initTestCase() { QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)); }
    void init()
    {
        // Under the test home, so that trashed files go to the test Trash on the same filesystem.
        QDir().mkpath(QDir::homePath());
        m_dir = new QTemporaryDir(QDir::homePath() + QStringLiteral("/t-XXXXXX"));
        QVERIFY(m_dir->isValid());
    }
    void cleanup() { delete m_dir; }

    void typedInput()
    {
        const QUrl base = QUrl::fromLocalFile(QStringLiteral("/usr/share"));
        QCOMPARE(FilesModel::urlFromInput(QStringLiteral("/etc/"), base), QUrl::fromLocalFile(QStringLiteral("/etc")));
        QCOMPARE(FilesModel::urlFromInput(QStringLiteral("~"), base), QUrl::fromLocalFile(QDir::homePath()));
        QCOMPARE(FilesModel::urlFromInput(QStringLiteral("doc"), base), QUrl::fromLocalFile(QStringLiteral("/usr/share/doc")));
        QCOMPARE(FilesModel::urlFromInput(QStringLiteral(".."), base), QUrl::fromLocalFile(QStringLiteral("/usr")));
        QCOMPARE(FilesModel::urlFromInput(QStringLiteral("trash:/"), base), QUrl(QStringLiteral("trash:/")));
        QCOMPARE(FilesModel::urlFromInput(QStringLiteral("  "), base), base);
    }

    void listingSortsFoldersFirstAndHidesDotFiles()
    {
        QDir(m_dir->path()).mkdir(QStringLiteral("zeta"));
        put(p(QStringLiteral("file10")));
        put(p(QStringLiteral("File2")));
        put(p(QStringLiteral(".secret")));
        FilesModel m;
        open(m, m_dir->path(), 3);
        QCOMPARE(names(m), QStringList({QStringLiteral("zeta"), QStringLiteral("File2"), QStringLiteral("file10")}));
        m.setShowHidden(true);
        QTRY_COMPARE(m.count(), 4);
        m.setShowHidden(false);
        QTRY_COMPARE(m.count(), 3);
        m.setFilter(QStringLiteral("FILE"));
        QCOMPARE(m.count(), 2);
    }

    void hiddenByTheFilterIsNoLongerSelected()
    {
        put(p(QStringLiteral("apple")));
        put(p(QStringLiteral("banana")));
        FilesModel m;
        open(m, m_dir->path(), 2);
        m.selectAll();
        QCOMPARE(m.selectionCount(), 2);
        m.setFilter(QStringLiteral("app"));
        QCOMPARE(m.selectionCount(), 1);
    }

    void selection()
    {
        for (const char *n : {"a", "b", "c", "d"})
            put(p(QLatin1String(n)));
        FilesModel m;
        open(m, m_dir->path(), 4);
        m.select(0, false, false);
        m.select(2, false, true);
        QCOMPARE(m.selectionCount(), 3);
        m.select(1, true, false);
        QCOMPARE(m.selectionCount(), 2);
        m.select(3, false, false);
        QCOMPARE(m.selectionCount(), 1);
        QCOMPARE(m.firstSelected(), 3);
    }

    void history()
    {
        QDir(m_dir->path()).mkdir(QStringLiteral("sub"));
        FilesModel m;
        open(m, m_dir->path(), 1);
        m.activate(0);
        QCOMPARE(m.title(), QStringLiteral("sub"));
        QVERIFY(m.canBack());
        m.back();
        QCOMPARE(m.location(), m_dir->path());
        m.forward();
        QCOMPARE(m.title(), QStringLiteral("sub"));
        m.up();
        QCOMPARE(m.location(), m_dir->path());
    }

    void newFolderAndRename()
    {
        FilesModel m;
        open(m, m_dir->path(), 0);
        m.newFolder(QStringLiteral("made"));
        QTRY_VERIFY(QDir(p(QStringLiteral("made"))).exists());
        m.newTextFile(QStringLiteral("note.txt"));
        QTRY_COMPARE(m.count(), 2);
        m.rename(1, QStringLiteral("renamed.txt"));
        QTRY_VERIFY(QFile::exists(p(QStringLiteral("renamed.txt"))));
        QVERIFY(!QFile::exists(p(QStringLiteral("note.txt"))));
        m.rename(1, QStringLiteral("../escape"));
        QTest::qWait(200);
        QVERIFY(QFile::exists(p(QStringLiteral("renamed.txt"))));
    }

    void copyAndMove()
    {
        QDir(m_dir->path()).mkdir(QStringLiteral("from"));
        QDir(m_dir->path()).mkdir(QStringLiteral("to"));
        put(p(QStringLiteral("from/one.txt")), "data");
        FilesModel m;
        open(m, p(QStringLiteral("from")), 1);
        m.selectAll();
        m.copy();
        m.paste(); // beside the original
        QTRY_COMPARE(m.count(), 2);
        m.openUrl(QUrl::fromLocalFile(p(QStringLiteral("to"))));
        QTRY_VERIFY(!m.loading());
        m.paste();
        QTRY_VERIFY(QFile::exists(p(QStringLiteral("to/one.txt"))));
        QVERIFY(QFile::exists(p(QStringLiteral("from/one.txt"))));

        QFile::remove(p(QStringLiteral("to/one.txt")));
        m.openUrl(QUrl::fromLocalFile(p(QStringLiteral("from"))));
        QTRY_COMPARE(m.count(), 2);
        m.select(0, false, false);
        const QString moved = m.nameAt(0);
        m.cut();
        m.openUrl(QUrl::fromLocalFile(p(QStringLiteral("to"))));
        QTRY_VERIFY(!m.loading());
        m.paste();
        QTRY_VERIFY(QFile::exists(p(QStringLiteral("to/") + moved)));
        QTRY_VERIFY(!QFile::exists(p(QStringLiteral("from/") + moved)));
    }

    void trashAndRestore()
    {
        put(p(QStringLiteral("gone.txt")), "keep me");
        FilesModel m;
        open(m, m_dir->path(), 1);
        m.selectAll();
        m.trash();
        QTRY_VERIFY(!QFile::exists(p(QStringLiteral("gone.txt"))));
        m.openUrl(QUrl(QStringLiteral("trash:/")));
        QTRY_VERIFY(names(m).contains(QStringLiteral("gone.txt")));
        QVERIFY(m.inTrash());
        QCOMPARE(m.title(), QStringLiteral("Trash"));
        m.select(names(m).indexOf(QStringLiteral("gone.txt")), false, false);
        m.restore();
        QTRY_VERIFY(QFile::exists(p(QStringLiteral("gone.txt"))));
    }

    void batchRenameKeepsExtensions()
    {
        put(p(QStringLiteral("a.txt")), "1");
        put(p(QStringLiteral("b.txt")), "2");
        FilesModel m;
        open(m, m_dir->path(), 2);
        m.selectAll();
        m.batchRename(QStringLiteral("note #"));
        QTRY_VERIFY(QFile::exists(p(QStringLiteral("note 1.txt"))));
        QTRY_VERIFY(QFile::exists(p(QStringLiteral("note 2.txt"))));
        QVERIFY(!QFile::exists(p(QStringLiteral("a.txt"))));
    }

    void dropMovesIntoAFolder()
    {
        QVERIFY(QDir(m_dir->path()).mkdir(QStringLiteral("in")));
        put(p(QStringLiteral("one.txt")), "1");
        FilesModel m;
        open(m, m_dir->path(), 2);
        const int file = names(m).indexOf(QStringLiteral("one.txt"));
        const QString data = m.dragData(file);
        QVERIFY(data.endsWith(QStringLiteral("one.txt\r\n")));
        // onto its own folder: nothing happens
        m.drop({m.urlAt(file)}, m.url());
        m.drop({m.urlAt(file)}, m.urlAt(names(m).indexOf(QStringLiteral("in"))));
        QTRY_VERIFY(QFile::exists(p(QStringLiteral("in/one.txt"))));
        QTRY_VERIFY(!QFile::exists(p(QStringLiteral("one.txt"))));
    }

    void searchFindsInSubfolders()
    {
        QVERIFY(QDir(m_dir->path()).mkpath(QStringLiteral("deep/er")));
        QVERIFY(QDir(m_dir->path()).mkpath(QStringLiteral(".hidden")));
        put(p(QStringLiteral("deep/er/Needle.txt")), "x");
        put(p(QStringLiteral(".hidden/needle.txt")), "x");
        put(p(QStringLiteral("hay.txt")), "x");
        FilesModel m;
        open(m, m_dir->path(), 2);
        m.search(QStringLiteral("needle"));
        QTRY_VERIFY(!m.loading());
        QTRY_COMPARE(m.count(), 1);
        QVERIFY(m.urlAt(0).toLocalFile().endsWith(QStringLiteral("deep/er/Needle.txt")));
        m.select(0, false, false);
        QCOMPARE(m.preview().value(QStringLiteral("text")).toString(), QStringLiteral("x"));
        m.endSearch();
        QTRY_COMPARE(m.count(), 2);
    }

    void bookmarksAreAddedAndRemoved()
    {
        FilesModel m;
        const QUrl url = QUrl::fromLocalFile(m_dir->path());
        const auto find = [&]() {
            for (const QVariant &v : m.places())
                if (v.toMap().value(QStringLiteral("url")).toUrl() == url)
                    return v.toMap();
            return QVariantMap();
        };
        QVERIFY(find().isEmpty());
        m.addBookmark(url);
        QTRY_VERIFY(!find().isEmpty());
        QVERIFY(find().value(QStringLiteral("bookmark")).toBool());
        m.removeBookmark(find().value(QStringLiteral("row")).toInt());
        QTRY_VERIFY(find().isEmpty());
    }

    void places()
    {
        FilesModel m;
        const QVariantList places = m.places();
        QCOMPARE(places.first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Home"));
        QStringList all;
        for (const QVariant &v : places)
            all << v.toMap().value(QStringLiteral("url")).toUrl().toString();
        QVERIFY(all.contains(QStringLiteral("trash:/")));
    }
};

QTEST_MAIN(TestFiles)
#include "tst_files.moc"
