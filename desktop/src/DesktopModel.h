// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QHash>
#include <QList>
#include <QPoint>
#include <QString>
#include <QStringList>

// The icons on the desktop: a Home shortcut and the files of the XDG desktop directory, each in its own grid cell.
// Cells are filled column by column and remembered by file name.
class DesktopModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role { NameRole = Qt::UserRole + 1, LabelRole, IconRole, ThumbnailRole, ColumnRole, RowRole, UntrustedRole };

    explicit DesktopModel(const QString &dir, const QString &layoutFile, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Items are addressed by name; Home is "::home".
    Q_INVOKABLE void setRows(int rows);
    Q_INVOKABLE bool move(const QString &name, int column, int row);
    Q_INVOKABLE bool rename(const QString &name, const QString &newName);
    Q_INVOKABLE int trash(const QStringList &names);
    Q_INVOKABLE bool open(const QString &name);
    Q_INVOKABLE bool allowLaunching(const QString &name);
    Q_INVOKABLE void reload();

    static const QString kHome;

private:
    struct Item
    {
        QString name, label, icon, thumbnail, path;
        QPoint cell;
        bool untrusted = false; // a .desktop file without the executable bit
    };

    Item describe(const QString &path) const;
    int find(const QString &name) const;
    void place();
    void saveLayout() const;

    QString m_dir, m_layoutFile;
    QList<Item> m_items;
    QHash<QString, QPoint> m_cells;
    QFileSystemWatcher m_watcher;
    int m_rows = 6;
};
