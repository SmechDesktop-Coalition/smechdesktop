// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "DesktopBackend.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QTest>

class TstDesktop : public QObject
{
    Q_OBJECT
    QTemporaryDir m_tmp;

    void put(const QString &path, const QByteArray &text)
    {
        QDir().mkpath(QFileInfo(path).path());
        QFile f(path);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(text);
    }

private Q_SLOTS:
    void init()
    {
        qputenv("XDG_CONFIG_HOME", (m_tmp.path() + "/user").toUtf8());
        qputenv("XDG_CONFIG_DIRS", (m_tmp.path() + "/system").toUtf8());
        qputenv("SMECHDESKTOP_DESKTOP_DIR", (m_tmp.path() + "/Desktop").toUtf8());
        qunsetenv("SMECHDESKTOP_WALLPAPER");
        qunsetenv("SMECHDESKTOP_BG_COLOR");
        QFile::remove(DesktopBackend::userConfigPath());
    }

    void userValueBeatsSystemValue()
    {
        put(m_tmp.path() + "/system/smechdesktop-branding.conf", "BackgroundColor=#111111\n");
        QCOMPARE(DesktopBackend().color(), QColor(0x11, 0x11, 0x11));
        put(DesktopBackend::userConfigPath(), "BackgroundColor=#222222\n");
        QCOMPARE(DesktopBackend().color(), QColor(0x22, 0x22, 0x22));
    }

    // What a distribution flavor does: a file in /etc/xdg, no user settings, no GUI.
    void adminDirBeatsPackagedBranding()
    {
        const QString packaged = m_tmp.path() + "/usr/share/smechdesktop/xdg";
        const QString etc = m_tmp.path() + "/etc/xdg";
        qputenv("XDG_CONFIG_DIRS", (packaged + ":" + etc).toUtf8());
        put(packaged + "/smechdesktop-branding.conf", "BackgroundColor=#111111\nStartIcon=packaged\n");
        put(etc + "/smechdesktop-branding.conf", "BackgroundColor=#333333\n");
        QCOMPARE(DesktopBackend().color(), QColor(0x33, 0x33, 0x33));
        // keys the flavor does not set still come from the packaged file
        QCOMPARE(DesktopBackend::brandValue("StartIcon"), QString("packaged"));
    }

    void setWallpaperKeepsOtherKeys()
    {
        const QString image = m_tmp.path() + "/w.png";
        QImage img(4, 4, QImage::Format_RGB32);
        img.fill(Qt::red);
        QVERIFY(img.save(image));
        put(DesktopBackend::userConfigPath(), "# mine\nStartIcon=x\n");
        DesktopBackend backend;
        QVERIFY(backend.setWallpaper(QUrl::fromLocalFile(image).toString()));
        QCOMPARE(backend.wallpaper(), QUrl::fromLocalFile(image));
        QFile f(DesktopBackend::userConfigPath());
        QVERIFY(f.open(QIODevice::ReadOnly));
        const QByteArray text = f.readAll();
        QVERIFY(text.contains("# mine\n"));
        QVERIFY(text.contains("StartIcon=x\n"));
    }

    void badInputIsRejected()
    {
        DesktopBackend backend;
        put(m_tmp.path() + "/not-an-image.png", "hello");
        QVERIFY(!backend.setWallpaper(m_tmp.path() + "/not-an-image.png"));
        QVERIFY(!backend.setWallpaper("relative.png"));
        QVERIFY(!backend.setWallpaper("/a\nStartIcon=y"));
        QVERIFY(!backend.setMode("sideways"));
    }

    void slideshowAndScreenWallpapers()
    {
        const QString folder = m_tmp.path() + "/pics";
        QDir().mkpath(folder);
        QImage image(4, 4, QImage::Format_RGB32);
        image.fill(Qt::red);
        QVERIFY(image.save(folder + "/a.png"));
        QVERIFY(image.save(folder + "/b.png"));

        DesktopBackend backend;
        backend.setOutputs({"HDMI-A-1", "eDP-1"});
        QVERIFY(!backend.setSlideshow(m_tmp.path() + "/nowhere"));
        QVERIFY(backend.setSlideshow(folder));
        QVERIFY(backend.slideshow());
        QCOMPARE(backend.wallpaper(), QUrl::fromLocalFile(folder + "/a.png"));
        backend.nextWallpaper();
        QCOMPARE(backend.wallpaper(), QUrl::fromLocalFile(folder + "/b.png"));

        QVERIFY(!backend.setOutputWallpaper("DP-9", folder + "/a.png"));
        QVERIFY(backend.setOutputWallpaper("eDP-1", folder + "/a.png"));
        QCOMPARE(backend.perOutput().value("eDP-1").toUrl(), QUrl::fromLocalFile(folder + "/a.png"));
        QVERIFY(!backend.perOutput().contains("HDMI-A-1"));

        // one picture for everything ends both
        QVERIFY(backend.setWallpaper(folder + "/b.png"));
        QVERIFY(!backend.slideshow());
        QVERIFY(backend.perOutput().isEmpty());
        QCOMPARE(backend.wallpaper(), QUrl::fromLocalFile(folder + "/b.png"));
    }

    // Settings writes under [Branding]; a line the desktop left above it must not win over that.
    void wallpaperIsWrittenWhereSettingsWritesIt()
    {
        const QString image = m_tmp.path() + "/w.png";
        QImage picture(4, 4, QImage::Format_RGB32);
        picture.fill(Qt::blue);
        QVERIFY(picture.save(image));
        put(DesktopBackend::userConfigPath(), "Wallpaper=/old.png\n\n[Branding]\nName=X\n");
        DesktopBackend backend;
        QVERIFY(backend.setWallpaper(image));
        QFile file(DesktopBackend::userConfigPath());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray text = file.readAll();
        QVERIFY(!text.contains("/old.png"));
        QVERIFY(text.indexOf("Wallpaper=") > text.indexOf("[Branding]"));
    }

    void newNamesDoNotOverwrite()
    {
        DesktopBackend backend;
        const QString first = backend.newFolder();
        const QString second = backend.newFolder();
        QVERIFY(QFileInfo(first).isDir());
        QVERIFY(second.endsWith("New folder 2"));
        QVERIFY(backend.newTextFile().endsWith("New file.txt"));
        QVERIFY(backend.newTextFile().endsWith("New file 2.txt"));
    }
};

QTEST_GUILESS_MAIN(TstDesktop)
#include "tst_desktop.moc"
