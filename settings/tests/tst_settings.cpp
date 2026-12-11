// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Backend.h"
#include "ConfigFile.h"
#include "SystemInfo.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

static QString slurp(const QString &path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

static void spit(const QString &path, const QString &text)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY2(f.open(QIODevice::WriteOnly), "cannot write the fixture");
    f.write(text.toUtf8());
}

class SettingsTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // No real desktop is touched: no bar to restart and no KWin to ask.
        qputenv("PATH", "/nonexistent");
    }

    // ---------------- ConfigFile ----------------

    void missingFileIsEmpty()
    {
        QTemporaryDir d;
        ConfigFile f(d.filePath("nope/none.conf"));
        QVERIFY(f.load());
        QVERIFY(!f.contains("", "a"));
        QCOMPARE(f.value("", "a", "fallback"), QString("fallback"));
        QVERIFY(f.save()); // nothing changed, nothing written
        QVERIFY(!QFileInfo::exists(d.filePath("nope")));
    }

    void unknownKeysCommentsAndOrderSurvive()
    {
        QTemporaryDir d;
        const QString p = d.filePath("kwinrc");
        const QString original = "# my comment\n[Windows]\nFocusPolicy=ClickToFocus\nWeird=thing\n\n[Other]\nx=1\n";
        spit(p, original);
        ConfigFile f(p);
        QVERIFY(f.load());
        f.setValue("Windows", "FocusPolicy", "FocusFollowsMouse");
        QVERIFY(f.save());
        QCOMPARE(slurp(p), QString("# my comment\n[Windows]\nFocusPolicy=FocusFollowsMouse\nWeird=thing\n\n[Other]\nx=1\n"));
    }

    void settingTheCurrentValueChangesNothing()
    {
        QTemporaryDir d;
        const QString p = d.filePath("a.conf");
        const QString original = "  odd = spacing \n;semi\n[S]\nk = v\n";
        spit(p, original);
        ConfigFile f(p);
        QVERIFY(f.load());
        f.setValue("S", "k", "v");
        QVERIFY(!f.isDirty());
        QVERIFY(f.save());
        QCOMPARE(slurp(p), original); // byte for byte
    }

    void newKeyGoesAtTheEndOfItsSection()
    {
        QTemporaryDir d;
        const QString p = d.filePath("kwinrc");
        spit(p, "[Windows]\nA=1\n\n[Desktops]\nNumber=4\n");
        ConfigFile f(p);
        f.load();
        f.setValue("Windows", "FocusPolicy", "ClickToFocus");
        f.save();
        QCOMPARE(slurp(p), QString("[Windows]\nA=1\nFocusPolicy=ClickToFocus\n\n[Desktops]\nNumber=4\n"));
    }

    void newSectionIsAppended()
    {
        QTemporaryDir d;
        const QString p = d.filePath("kwinrc");
        spit(p, "[Windows]\nA=1\n");
        ConfigFile f(p);
        f.load();
        f.setValue("Desktops", "Number", "6");
        f.save();
        QCOMPARE(slurp(p), QString("[Windows]\nA=1\n\n[Desktops]\nNumber=6\n"));
    }

    void headerlessFileKeepsItsKeysAtTheTop()
    {
        QTemporaryDir d;
        const QString p = d.filePath("smechbar.conf");
        spit(p, "pinned=a,b\nlabels=false\n");
        ConfigFile f(p);
        f.load();
        f.setValue("", "labels", "true");
        f.setValue("", "week_starts_sunday", "true");
        f.save();
        QCOMPARE(slurp(p), QString("pinned=a,b\nlabels=true\nweek_starts_sunday=true\n"));
    }

    void removeAndReadBack()
    {
        QTemporaryDir d;
        const QString p = d.filePath("c.conf");
        spit(p, "[S]\na=1\nb=2\n");
        ConfigFile f(p);
        f.load();
        QVERIFY(f.remove("S", "a"));
        QVERIFY(!f.remove("S", "a"));
        f.save();
        ConfigFile g(p);
        g.load();
        QVERIFY(!g.contains("S", "a"));
        QCOMPARE(g.value("S", "b"), QString("2"));
    }

    void saveCreatesParentDirectoriesAndLeavesNoTemporaryFile()
    {
        QTemporaryDir d;
        const QString p = d.filePath("deep/er/smechbar.conf");
        ConfigFile f(p);
        f.load();
        f.setValue("", "labels", "true");
        QVERIFY(f.save());
        QCOMPARE(slurp(p), QString("labels=true\n"));
        QCOMPARE(QDir(d.filePath("deep/er")).entryList(QDir::Files | QDir::NoDotAndDotDot), QStringList{"smechbar.conf"});
    }

    void crlfFilesAreRead()
    {
        QTemporaryDir d;
        const QString p = d.filePath("w.conf");
        spit(p, "[S]\r\nk=v\r\n");
        ConfigFile f(p);
        f.load();
        QCOMPARE(f.value("S", "k"), QString("v"));
    }

    // ---------------- SystemInfo ----------------

    void systemInfoReadsAFixtureTree()
    {
        QTemporaryDir root;
        spit(root.filePath("etc/os-release"), "NAME=\"Test OS\"\nPRETTY_NAME=\"Test OS 1.2 (fixture)\"\nID=test\n");
        spit(root.filePath("proc/cpuinfo"), "processor\t: 0\nmodel name\t: Fixture CPU @ 3.00GHz\n\nprocessor\t: 1\nmodel name\t: Fixture CPU @ 3.00GHz\n");
        spit(root.filePath("proc/meminfo"), "MemTotal:       16384000 kB\nMemFree:         1000000 kB\nMemAvailable:    8192000 kB\n");
        spit(root.filePath("proc/uptime"), "190000.55 700000.10\n");
        spit(root.filePath("sys/class/drm/card0/device/uevent"), "DRIVER=amdgpu\nPCI_ID=1002:73DF\n");
        spit(root.filePath("sys/class/drm/card0-HDMI-A-1/device/uevent"), "DRIVER=should-be-ignored\n"); // a connector, not a card

        SystemInfo info(root.path());
        const QString text = info.asText();
        QVERIFY2(text.contains("Operating system: Test OS 1.2 (fixture)"), qPrintable(text));
        QVERIFY2(text.contains("Processor: Fixture CPU @ 3.00GHz (2 threads)"), qPrintable(text));
        QVERIFY2(text.contains("Memory: 15.6 GiB, 7.8 GiB available"), qPrintable(text));
        QVERIFY2(text.contains("Graphics driver: amdgpu"), qPrintable(text));
        QVERIFY2(!text.contains("should-be-ignored"), qPrintable(text));
        QVERIFY2(text.contains("Uptime: 2 days, 4 hours"), qPrintable(text));
        // a fixture tree has no packages and no disk to ask: nothing is invented
        QVERIFY2(text.contains("SmechBar: not installed"), qPrintable(text));
        QVERIFY(!text.contains("Disk"));
    }

    void systemInfoSaysUnknownWhenFilesAreMissing()
    {
        QTemporaryDir empty;
        SystemInfo info(empty.path());
        const QString text = info.asText();
        QVERIFY2(text.contains("Operating system: unknown"), qPrintable(text));
        QVERIFY2(text.contains("Processor: unknown"), qPrintable(text));
        QVERIFY2(text.contains("Memory: unknown"), qPrintable(text));
        QVERIFY2(text.contains("Graphics driver: unknown"), qPrintable(text));
    }

    void humanReadableSizesAndDurations()
    {
        QCOMPARE(SystemInfo::humanBytes(512LL * 1024 * 1024), QString("512 MiB"));
        QCOMPARE(SystemInfo::humanBytes(3LL * 1024 * 1024 * 1024), QString("3.0 GiB"));
        QCOMPARE(SystemInfo::humanDuration(60), QString("1 minute"));
        QCOMPARE(SystemInfo::humanDuration(3 * 3600 + 5 * 60), QString("3 hours, 5 minutes"));
        QCOMPARE(SystemInfo::humanDuration(86400 + 3600), QString("1 day, 1 hour"));
    }

    // ---------------- Backend ----------------

    void validationAcceptsGoodAndRejectsBadValues()
    {
        Backend b;
        QVERIFY(b.validate("brand", "Branding", "AccentColor", "#e8923a").isEmpty());
        QVERIFY(!b.validate("brand", "Branding", "AccentColor", "e8923a").isEmpty());
        QVERIFY(!b.validate("brand", "Branding", "AccentColor", "#e8923").isEmpty());
        QVERIFY(b.validate("kwin", "Desktops", "Number", "4").isEmpty());
        QVERIFY(!b.validate("kwin", "Desktops", "Number", "0").isEmpty());
        QVERIFY(!b.validate("kwin", "Desktops", "Number", "21").isEmpty());
        QVERIFY(!b.validate("kwin", "Desktops", "Number", "four").isEmpty());
        QVERIFY(b.validate("kwin", "org.kde.kdecoration2", "ButtonsOnRight", "IAX").isEmpty());
        QVERIFY(!b.validate("kwin", "org.kde.kdecoration2", "ButtonsOnRight", "IAXZ").isEmpty());
        QVERIFY(b.validate("kwin", "Windows", "FocusPolicy", "FocusFollowsMouse").isEmpty());
        QVERIFY(!b.validate("kwin", "Windows", "FocusPolicy", "Sometimes").isEmpty());
        QVERIFY(b.validate("bar", "", "labels", "true").isEmpty());
        QVERIFY(!b.validate("bar", "", "labels", "maybe").isEmpty());
        QVERIFY(!b.validate("bar", "", "pinned", QString(300, 'x')).isEmpty());
        QVERIFY(!b.validate("bar", "", "pinned", "a\nb").isEmpty());
    }

    void onlyKnownSettingsCanBeWritten()
    {
        Backend b;
        QVERIFY(!b.validate("kwin", "Windows", "SomethingElse", "x").isEmpty());
        QVERIFY(!b.validate("passwd", "", "root", "x").isEmpty());
        QVERIFY(!b.validate("bar", "Evil", "labels", "true").isEmpty());
        QVERIFY(!b.stage("kwin", "Compositing", "Backend", "OpenGL").isEmpty());
        QVERIFY(!b.stageReset("kwin", "Compositing", "Backend").isEmpty());
        QCOMPARE(b.pendingCount(), 0);
    }

    void stageApplyWritesOnlyTheUserFileAndKeepsOtherLines()
    {
        QTemporaryDir cfg;
        qputenv("XDG_CONFIG_HOME", cfg.path().toUtf8());
        qputenv("XDG_CONFIG_DIRS", "/nonexistent");
        const QString bar = cfg.filePath("smechbar/smechbar.conf");
        spit(bar, "# kept\nexperimental=1\nlabels=false\n");

        Backend b;
        QSignalSpy pending(&b, &Backend::pendingChanged);
        QSignalSpy reloaded(&b, &Backend::reloaded);
        QVERIFY(b.stage("bar", "", "labels", "true").isEmpty());
        QVERIFY(b.stage("bar", "", "week_starts_sunday", "true").isEmpty());
        QCOMPARE(b.pendingCount(), 2);
        QVERIFY(b.apply().isEmpty());
        QCOMPARE(b.pendingCount(), 0);
        QVERIFY(reloaded.count() >= 1);
        QVERIFY(pending.count() >= 2);
        QCOMPARE(slurp(bar), QString("# kept\nexperimental=1\nlabels=true\nweek_starts_sunday=true\n"));
        QCOMPARE(b.read("bar", "", "labels"), QString("true"));
    }

    void stagingTheCurrentValueIsNotAChange()
    {
        QTemporaryDir cfg;
        qputenv("XDG_CONFIG_HOME", cfg.path().toUtf8());
        qputenv("XDG_CONFIG_DIRS", "/nonexistent");
        spit(cfg.filePath("smechbar/smechbar.conf"), "labels=true\n");
        Backend b;
        QVERIFY(b.stage("bar", "", "labels", "false").isEmpty());
        QCOMPARE(b.pendingCount(), 1);
        QVERIFY(b.stage("bar", "", "labels", "true").isEmpty()); // back to what is in effect
        QCOMPARE(b.pendingCount(), 0);
    }

    void discardWritesNothing()
    {
        QTemporaryDir cfg;
        qputenv("XDG_CONFIG_HOME", cfg.path().toUtf8());
        qputenv("XDG_CONFIG_DIRS", "/nonexistent");
        Backend b;
        QVERIFY(b.stage("kwin", "Desktops", "Number", "8").isEmpty());
        b.discard();
        QCOMPARE(b.pendingCount(), 0);
        QVERIFY(!QFileInfo::exists(cfg.filePath("kwinrc")));
    }

    void valuesFallBackToThePackagedFile()
    {
        QTemporaryDir cfg, pkg;
        qputenv("XDG_CONFIG_HOME", cfg.path().toUtf8());
        qputenv("XDG_CONFIG_DIRS", pkg.path().toUtf8());
        spit(pkg.filePath("smechdesktop-branding.conf"), "[Branding]\nAccentColor=#e8923a\nBackgroundColor=#1e2a3a\n");
        Backend b;
        QCOMPARE(b.read("brand", "Branding", "AccentColor"), QString("#e8923a"));
        QVERIFY(b.stage("brand", "Branding", "AccentColor", "#112233").isEmpty());
        QVERIFY(b.apply().isEmpty());
        QCOMPARE(b.read("brand", "Branding", "AccentColor"), QString("#112233"));
        QCOMPARE(b.read("brand", "Branding", "BackgroundColor"), QString("#1e2a3a")); // untouched key still from the package
        // the packaged file itself is never written
        QCOMPARE(slurp(pkg.filePath("smechdesktop-branding.conf")), QString("[Branding]\nAccentColor=#e8923a\nBackgroundColor=#1e2a3a\n"));
        // a reset removes the key from the user's file and the packaged value is back
        QVERIFY(b.stageReset("brand", "Branding", "AccentColor").isEmpty());
        QVERIFY(b.apply().isEmpty());
        QCOMPARE(b.read("brand", "Branding", "AccentColor"), QString("#e8923a"));
    }
};

QTEST_GUILESS_MAIN(SettingsTest)
#include "tst_settings.moc"
