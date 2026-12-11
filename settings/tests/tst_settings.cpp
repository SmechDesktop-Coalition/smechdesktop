// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "Backend.h"
#include "ConfigFile.h"
#include "SystemInfo.h"
#include "Catalog.h"

#include <QDBusMessage>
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

// A fixture "system" with keyboard layouts, themes and applications, and a clean user config.
struct World
{
    QTemporaryDir root, cfg, pkg;
    World()
    {
        qputenv("XDG_CONFIG_HOME", cfg.path().toUtf8());
        qputenv("XDG_CONFIG_DIRS", pkg.path().toUtf8());
        qputenv("XDG_DATA_HOME", "/nonexistent");
        spit(root.filePath("usr/share/X11/xkb/rules/evdev.lst"),
             "! model\n  pc105  Generic 105\n\n! layout\n  us   English (US)\n  de   German\n  ro   Romanian\n  fr   French\n  es   Spanish\n  custom   A user-defined custom Layout\n\n! variant\n  nodeadkeys  de: German (no dead keys)\n");
        spit(root.filePath("usr/share/icons/breeze_cursors/cursors/left_ptr"), "x");
        spit(root.filePath("usr/share/icons/breeze_cursors/index.theme"), "[Icon Theme]\nName=Breeze\n");
        spit(root.filePath("usr/share/icons/breeze/index.theme"), "[Icon Theme]\nName=Breeze Icons\nDirectories=actions/32\n");
        spit(root.filePath("usr/share/applications/firefox.desktop"),
             "[Desktop Entry]\nType=Application\nName=Firefox\nExec=firefox %u\nMimeType=text/html;x-scheme-handler/http;x-scheme-handler/https;\n");
        spit(root.filePath("usr/share/applications/dolphin.desktop"), "[Desktop Entry]\nType=Application\nName=Dolphin\nExec=dolphin %u\nMimeType=inode/directory;\n");
        spit(root.filePath("usr/share/applications/konsole.desktop"),
             "[Desktop Entry]\nType=Application\nName=Konsole\nExec=konsole\nCategories=System;TerminalEmulator;\n");
        spit(root.filePath("usr/share/applications/hidden.desktop"), "[Desktop Entry]\nType=Application\nName=Hidden App\nExec=x\nNoDisplay=true\nMimeType=text/html;\n");
    }
};

class SettingsTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_root; // an empty stand-in for the system: no packaged files, no themes, no apps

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

    void theConfigChangedMessageIsTheOneKDESends()
    {
        // Captured from kwriteconfig6 --notify: path "/kxkbrc", interface org.kde.kconfig.notify, signal ConfigChanged,
        // arguments a{saay}: group -> the changed keys.  KWin reloads the keyboard layouts when it receives it.
        const QDBusMessage m = Backend::configChangedMessage("kxkbrc", {{"Layout", {"LayoutList", "Use"}}});
        QCOMPARE(m.type(), QDBusMessage::SignalMessage);
        QCOMPARE(m.path(), QString("/kxkbrc"));
        QCOMPARE(m.interface(), QString("org.kde.kconfig.notify"));
        QCOMPARE(m.member(), QString("ConfigChanged"));
        QCOMPARE(m.arguments().size(), 1);
        // The wire signature (a{saay}) only exists once a message is sent on a bus; tests/ui-settings.sh checks it live:
        // KWin reloads its settings when it receives this message.
    }

    // ---------------- every other setting ----------------

    void keyboardLayoutsAreValidatedAndWrittenTogetherWithTheirVariants()
    {
        World w;
        Backend b(w.root.path());
        QVERIFY(!b.stage("kbd", "Layout", "LayoutList", "us,xx").isEmpty());      // unknown code
        QVERIFY(!b.stage("kbd", "Layout", "LayoutList", "us,us").isEmpty());      // repeated
        QVERIFY(!b.stage("kbd", "Layout", "LayoutList", "us,de,ro,fr,es").isEmpty()); // more than four
        QVERIFY(!b.stage("kbd", "Layout", "LayoutList", "").isEmpty());
        QCOMPARE(b.pendingCount(), 0);
        QVERIFY(b.stage("kbd", "Layout", "LayoutList", "us,de,ro").isEmpty());
        QCOMPARE(b.pendingCount(), 1); // one logical change, however many lines it writes
        QVERIFY(b.stage("kbd", "Layout", "Options", "grp:alt_shift_toggle").isEmpty());
        QVERIFY(!b.stage("kbd", "Layout", "Options", "grp:evil").isEmpty());
        QVERIFY(b.apply().isEmpty());
        const QString text = slurp(w.cfg.filePath("kxkbrc"));
        QVERIFY2(text.contains("[Layout]"), qPrintable(text));
        QVERIFY2(text.contains("Use=true"), qPrintable(text));
        QVERIFY2(text.contains("LayoutList=us,de,ro"), qPrintable(text));
        QVERIFY2(text.contains("VariantList=,,\n"), qPrintable(text)); // one empty slot per layout
        QVERIFY2(text.contains("Options=grp:alt_shift_toggle"), qPrintable(text));
        QVERIFY2(text.contains("ResetOldOptions=true"), qPrintable(text));
    }

    void cursorAndIconThemesMustBeInstalled()
    {
        World w;
        Backend b(w.root.path());
        QVERIFY(b.stage("input", "Mouse", "cursorTheme", "breeze_cursors").isEmpty());
        QVERIFY(!b.stage("input", "Mouse", "cursorTheme", "no_such_theme").isEmpty());
        QVERIFY(!b.stage("input", "Mouse", "cursorTheme", "breeze").isEmpty()); // an icon theme without cursors
        QVERIFY(b.stage("input", "Mouse", "cursorSize", "48").isEmpty());
        QVERIFY(!b.stage("input", "Mouse", "cursorSize", "8").isEmpty());
        QVERIFY(!b.stage("input", "Mouse", "cursorSize", "999").isEmpty());
        QVERIFY(b.stage("globals", "Icons", "Theme", "breeze").isEmpty());
        QVERIFY(!b.stage("globals", "Icons", "Theme", "breeze_cursors").isEmpty()); // a cursor-only theme is not an icon theme
        QVERIFY(b.apply().isEmpty());
        const QString input = slurp(w.cfg.filePath("kcminputrc"));
        QVERIFY2(input.contains("cursorTheme=breeze_cursors") && input.contains("cursorSize=48"), qPrintable(input));
        QVERIFY2(slurp(w.cfg.filePath("kdeglobals")).contains("Theme=breeze"), "icon theme written");
    }

    void fontsAndFormatsAreChecked()
    {
        World w;
        Backend b(w.root.path());
        QVERIFY(b.stage("globals", "General", "font", "Noto Sans,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1").isEmpty());
        QVERIFY(b.stage("globals", "General", "fixed", "Hack,10").isEmpty());
        QVERIFY(!b.stage("globals", "General", "font", "no size here").isEmpty());
        QVERIFY(!b.stage("globals", "General", "font", "Noto Sans,huge").isEmpty());
        QVERIFY(b.stage("globals", "Formats", "LANG", "de_DE.UTF-8").isEmpty());
        QVERIFY(!b.stage("globals", "Formats", "LANG", "not a locale").isEmpty());
        QVERIFY(!b.stage("globals", "General", "ColorScheme", "Evil").isEmpty()); // not a managed key
        QVERIFY(b.apply().isEmpty());
        const QString text = slurp(w.cfg.filePath("kdeglobals"));
        QVERIFY2(text.contains("font=Noto Sans,11,-1,5,400,0,0,0,0,0,0,0,0,0,0,1") && text.contains("fixed=Hack,10") && text.contains("LANG=de_DE.UTF-8"), qPrintable(text));
    }

    void defaultAppsMustBeAbleToOpenTheType()
    {
        World w;
        Backend b(w.root.path());
        QVERIFY(b.stage("mime", "Default Applications", "x-scheme-handler/http", "firefox.desktop").isEmpty());
        QVERIFY(b.stage("mime", "Default Applications", "text/html", "firefox.desktop").isEmpty());
        QVERIFY(!b.stage("mime", "Default Applications", "inode/directory", "firefox.desktop").isEmpty()); // cannot open folders
        QVERIFY(!b.stage("mime", "Default Applications", "text/html", "hidden.desktop").isEmpty());         // NoDisplay entries are not offered
        QVERIFY(!b.stage("mime", "Default Applications", "x-scheme-handler/http", "../../evil.desktop").isEmpty());
        QVERIFY(!b.stage("mime", "Default Applications", "application/x-evil", "firefox.desktop").isEmpty());
        QVERIFY(b.stage("globals", "General", "TerminalService", "konsole.desktop").isEmpty());
        QVERIFY(!b.stage("globals", "General", "TerminalService", "firefox.desktop").isEmpty()); // not a terminal
        QVERIFY(b.apply().isEmpty());
        const QString mime = slurp(w.cfg.filePath("mimeapps.list"));
        QVERIFY2(mime.contains("[Default Applications]") && mime.contains("text/html=firefox.desktop"), qPrintable(mime));
        QVERIFY2(slurp(w.cfg.filePath("kdeglobals")).contains("TerminalApplication=konsole"), "the terminal's command is written with its service");
        // the choice can be taken back
        QVERIFY(b.stageReset("mime", "Default Applications", "text/html").isEmpty());
        QVERIFY(b.apply().isEmpty());
        QVERIFY(!slurp(w.cfg.filePath("mimeapps.list")).contains("text/html="));
    }

    void startupEntriesCanBeSwitchedOffAndOn()
    {
        World w;
        spit(w.pkg.filePath("autostart/foo.desktop"), "[Desktop Entry]\nType=Application\nName=Foo\nExec=foo\nOnlyShowIn=SmechDesktop;\n");
        spit(w.pkg.filePath("autostart/kde-only.desktop"), "[Desktop Entry]\nType=Application\nName=KDE only\nExec=k\nOnlyShowIn=KDE;\n");
        Backend b(w.root.path());
        Catalog c(w.root.path());
        QVariantList list = c.autostart();
        QCOMPARE(list.size(), 1); // the KDE-only entry does not apply to SmechDesktop
        QCOMPARE(list.first().toMap().value("id").toString(), QString("foo.desktop"));
        QVERIFY(list.first().toMap().value("enabled").toBool());

        QVERIFY(!b.stage("autostart:../evil.desktop", "Desktop Entry", "Hidden", "true").isEmpty());
        QVERIFY(!b.stage("autostart:kde-only.desktop", "Desktop Entry", "Hidden", "true").isEmpty()); // not listed
        QVERIFY(b.stage("autostart:foo.desktop", "Desktop Entry", "Hidden", "true").isEmpty());
        QVERIFY(b.apply().isEmpty());
        QCOMPARE(slurp(w.cfg.filePath("autostart/foo.desktop")), QString("[Desktop Entry]\nHidden=true\n"));
        QVERIFY(!c.autostart().first().toMap().value("enabled").toBool());
        QCOMPARE(slurp(w.pkg.filePath("autostart/foo.desktop")).contains("Hidden"), false); // the packaged file is untouched

        QVERIFY(b.stage("autostart:foo.desktop", "Desktop Entry", "Hidden", "false").isEmpty());
        QVERIFY(b.apply().isEmpty());
        QVERIFY2(!QFileInfo::exists(w.cfg.filePath("autostart/foo.desktop")), "enabling removes the override that only hid the entry");
        QVERIFY(c.autostart().first().toMap().value("enabled").toBool());
    }

    void theLockTimeoutIsOneChangeThatWritesAWholeStartupEntry()
    {
        World w;
        spit(w.pkg.filePath("autostart/smechdesktop-idle.desktop"),
             "[Desktop Entry]\nType=Application\nName=Idle\nExec=swayidle -w timeout 600 \"loginctl lock-session\" before-sleep \"loginctl lock-session\"\nOnlyShowIn=SmechDesktop;\n");
        Backend b(w.root.path());
        QCOMPARE(b.read("lock", "", "idle_minutes", "?"), QString("10"));
        QVERIFY(!b.stage("lock", "", "idle_minutes", "-1").isEmpty());
        QVERIFY(!b.stage("lock", "", "idle_minutes", "9999").isEmpty());
        QVERIFY(b.stage("lock", "", "idle_minutes", "15").isEmpty());
        QCOMPARE(b.pendingCount(), 1);
        QVERIFY(b.apply().isEmpty());
        const QString text = slurp(w.cfg.filePath("autostart/smechdesktop-idle.desktop"));
        QVERIFY2(text.contains("timeout 900 ") && text.contains("Type=Application") && text.contains("Hidden=false"), qPrintable(text));
        QCOMPARE(b.read("lock", "", "idle_minutes", "?"), QString("15"));
        QVERIFY(b.stage("lock", "", "idle_minutes", "0").isEmpty()); // never
        QVERIFY(b.apply().isEmpty());
        QVERIFY(slurp(w.cfg.filePath("autostart/smechdesktop-idle.desktop")).contains("Hidden=true"));
        QCOMPARE(b.read("lock", "", "idle_minutes", "?"), QString("0"));
        QVERIFY(b.stageReset("lock", "", "idle_minutes").isEmpty()); // back to the packaged entry
        QVERIFY(b.apply().isEmpty());
        QVERIFY(!QFileInfo::exists(w.cfg.filePath("autostart/smechdesktop-idle.desktop")));
        QCOMPARE(b.read("lock", "", "idle_minutes", "?"), QString("10"));
    }

    void makoStartsFromACopyOfThePackagedConfig()
    {
        World w;
        const QString packaged = "# styling that must survive\nbackground-color=#1e2126ee\nanchor=top-right\ndefault-timeout=6000\n";
        spit(w.pkg.filePath("mako/config"), packaged);
        Backend b(w.root.path());
        QCOMPARE(b.read("mako", "", "default-timeout"), QString("6000"));
        QVERIFY(b.stage("mako", "", "default-timeout", "3000").isEmpty());
        QVERIFY(b.stage("mako", "", "anchor", "bottom-right").isEmpty());
        QVERIFY(!b.stage("mako", "", "anchor", "nowhere").isEmpty());
        QVERIFY(!b.stage("mako", "", "default-timeout", "9999999").isEmpty());
        QVERIFY(b.apply().isEmpty());
        const QString text = slurp(w.cfg.filePath("mako/config"));
        QVERIFY2(text.contains("background-color=#1e2126ee") && text.contains("# styling that must survive"), qPrintable(text)); // not lost
        QVERIFY2(text.contains("default-timeout=3000") && text.contains("anchor=bottom-right"), qPrintable(text));
        QCOMPARE(slurp(w.pkg.filePath("mako/config")), packaged); // the packaged file is untouched
    }

    void catalogListsAreSortedFilteredAndHonest()
    {
        World w;
        Catalog c(w.root.path());
        const QStringList layouts = Catalog::values(c.layouts());
        QVERIFY(layouts.contains("us") && layouts.contains("ro"));
        QVERIFY(!layouts.contains("nodeadkeys")); // a variant, not a layout
        QVERIFY(!layouts.contains("custom"));     // the placeholder entry
        QCOMPARE(Catalog::values(c.cursorThemes()), QStringList{"breeze_cursors"});
        QCOMPARE(Catalog::values(c.iconThemes()), QStringList{"breeze"});
        QCOMPARE(Catalog::values(c.apps("text/html")), QStringList{"firefox.desktop"}); // NoDisplay is hidden
        QCOMPARE(Catalog::values(c.terminals()), QStringList{"konsole.desktop"});
        QCOMPARE(c.desktopExec("firefox.desktop"), QString("firefox"));
        QVERIFY(c.locales().isEmpty()); // only the real system is asked
    }

    // ---------------- Backend ----------------

    void validationAcceptsGoodAndRejectsBadValues()
    {
        Backend b(m_root.path());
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
        Backend b(m_root.path());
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
        qputenv("XDG_DATA_HOME", "/nonexistent");
        const QString bar = cfg.filePath("smechbar/smechbar.conf");
        spit(bar, "# kept\nexperimental=1\nlabels=false\n");

        Backend b(m_root.path());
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
        qputenv("XDG_DATA_HOME", "/nonexistent");
        spit(cfg.filePath("smechbar/smechbar.conf"), "labels=true\n");
        Backend b(m_root.path());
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
        qputenv("XDG_DATA_HOME", "/nonexistent");
        Backend b(m_root.path());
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
        qputenv("XDG_DATA_HOME", "/nonexistent");
        spit(pkg.filePath("smechdesktop-branding.conf"), "[Branding]\nAccentColor=#e8923a\nBackgroundColor=#1e2a3a\n");
        Backend b(m_root.path());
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
