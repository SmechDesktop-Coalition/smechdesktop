// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QTimer>
#include <QVariantMap>
#include <QObject>
#include <QString>
#include <QUrl>

// What the desktop shows and what its right-click menu does.  Values come from smechdesktop-branding.conf, looked up
// like libexec/smechdesktop-brand does; changes are written to the user's copy only.
class DesktopBackend : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.smechdesktop.Desktop")
    Q_PROPERTY(QUrl wallpaper READ wallpaper NOTIFY changed)
    Q_PROPERTY(QColor color READ color NOTIFY changed)
    Q_PROPERTY(QString mode READ mode NOTIFY changed)
    Q_PROPERTY(QVariantMap perOutput READ perOutput NOTIFY changed)
    Q_PROPERTY(bool slideshow READ slideshow NOTIFY changed)

public:
    explicit DesktopBackend(QObject *parent = nullptr);

    QUrl wallpaper() const { return m_wallpaper; }
    QColor color() const { return m_color; }
    QString mode() const { return m_mode; }
    QVariantMap perOutput() const { return m_perOutput; } // screen name -> wallpaper URL, where one was chosen
    bool slideshow() const { return m_slides.isActive(); }
    // The screens there are, so that their own wallpapers can be looked up.
    void setOutputs(const QStringList &outputs);

    static QString brandValue(const QString &key, const QString &fallback = QString());
    static QString userConfigPath();
    static QString desktopDir();

public Q_SLOTS:
    Q_SCRIPTABLE void reload();
    // Accepts a path or a file: URL.  Returns false when it is not a readable image.
    Q_SCRIPTABLE bool setWallpaper(const QString &pathOrUrl);
    bool setMode(const QString &mode);
    // A picture for one screen only.
    Q_SCRIPTABLE bool setOutputWallpaper(const QString &output, const QString &pathOrUrl);
    // Shows the pictures of a folder in turn.  Returns false when it holds none.
    Q_SCRIPTABLE bool setSlideshow(const QString &pathOrUrl);
    Q_SCRIPTABLE void stopSlideshow();
    Q_SCRIPTABLE void nextWallpaper();
    // Both return the path of what was created, or an empty string.
    QString newFolder();
    QString newTextFile();
    void openTerminal();
    void openSettings(const QString &page);

Q_SIGNALS:
    void changed();

private:
    void watch();
    bool write(const QString &key, const QString &value, const QStringList &drop = {});
    static QStringList pictures(const QString &folder);
    static QString unusedName(const QString &dir, const QString &stem, const QString &suffix);

    QFileSystemWatcher m_watcher;
    QUrl m_wallpaper;
    QColor m_color;
    QString m_mode;
    QStringList m_outputs;
    QVariantMap m_perOutput;
    QTimer m_slides;
    QString m_slideFolder;
    int m_slide = 0;
};
