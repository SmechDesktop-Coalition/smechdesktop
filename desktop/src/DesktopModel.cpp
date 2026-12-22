// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "DesktopModel.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QProcess>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>

const QString DesktopModel::kHome = QStringLiteral("::home");

DesktopModel::DesktopModel(const QString &dir, const QString &layoutFile, QObject *parent)
    : QAbstractListModel(parent), m_dir(dir), m_layoutFile(layoutFile)
{
    QFile f(m_layoutFile);
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        for (auto it = o.begin(); it != o.end(); ++it) {
            const QJsonArray a = it.value().toArray();
            if (a.size() == 2)
                m_cells.insert(it.key(), QPoint(a[0].toInt(), a[1].toInt()));
        }
    }
    QDir().mkpath(m_dir);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &DesktopModel::reload);
    m_watcher.addPath(m_dir);
    reload();
}

int DesktopModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_items.size());
}

QHash<int, QByteArray> DesktopModel::roleNames() const
{
    return {{NameRole, "name"}, {LabelRole, "label"}, {IconRole, "iconName"}, {ThumbnailRole, "thumbnail"},
            {ColumnRole, "column"}, {RowRole, "gridRow"}, {UntrustedRole, "untrusted"}};
}

QVariant DesktopModel::data(const QModelIndex &index, int role) const
{
    if (index.row() < 0 || index.row() >= m_items.size())
        return {};
    const Item &i = m_items.at(index.row());
    switch (role) {
    case NameRole: return i.name;
    case LabelRole: return i.label;
    case IconRole: return i.icon;
    case ThumbnailRole: return i.thumbnail;
    case ColumnRole: return i.cell.x();
    case RowRole: return i.cell.y();
    case UntrustedRole: return i.untrusted;
    }
    return {};
}

DesktopModel::Item DesktopModel::describe(const QString &path) const
{
    const QFileInfo info(path);
    Item item;
    item.name = info.fileName();
    item.label = item.name;
    item.path = path;
    if (info.isDir()) {
        item.icon = QStringLiteral("smechdesktop-folder");
        return item;
    }
    if (item.name.endsWith(QLatin1String(".desktop"))) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            bool entry = false;
            for (const QString &line : QString::fromUtf8(f.read(65536)).split(QLatin1Char('\n'))) {
                if (line.startsWith(QLatin1Char('[')))
                    entry = line.trimmed() == QLatin1String("[Desktop Entry]");
                else if (entry && line.startsWith(QLatin1String("Name=")))
                    item.label = line.mid(5).trimmed();
                else if (entry && line.startsWith(QLatin1String("Icon=")))
                    item.icon = line.mid(5).trimmed();
            }
        }
        item.untrusted = !info.isExecutable();
        // An untrusted file must not look like the program it claims to be.
        if (item.untrusted) {
            item.label = item.name;
            item.icon = QStringLiteral("text-x-generic");
        }
        if (item.icon.isEmpty())
            item.icon = QStringLiteral("application-x-executable");
        return item;
    }
    const QMimeType type = QMimeDatabase().mimeTypeForFile(info);
    item.icon = type.iconName();
    if (type.name().startsWith(QLatin1String("image/")) && info.size() < 20 * 1024 * 1024)
        item.thumbnail = QUrl::fromLocalFile(path).toString();
    return item;
}

void DesktopModel::reload()
{
    beginResetModel();
    m_items.clear();
    Item home;
    home.name = kHome;
    home.label = tr("Home");
    home.icon = QStringLiteral("user-home");
    home.path = QDir::homePath();
    m_items << home;
    const auto entries = QDir(m_dir).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot,
                                                   QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo &e : entries)
        m_items << describe(e.absoluteFilePath());
    place();
    endResetModel();
}

// Keep remembered cells that are free and on screen; give the others the first free cell, column by column.
void DesktopModel::place()
{
    QSet<QPair<int, int>> used;
    QList<int> homeless;
    for (int i = 0; i < m_items.size(); ++i) {
        const auto it = m_cells.constFind(m_items[i].name);
        if (it != m_cells.constEnd() && it->x() >= 0 && it->y() >= 0 && it->y() < m_rows && !used.contains({it->x(), it->y()})) {
            m_items[i].cell = *it;
            used.insert({it->x(), it->y()});
        } else {
            homeless << i;
        }
    }
    int column = 0, row = 0;
    for (int i : std::as_const(homeless)) {
        while (used.contains({column, row})) {
            if (++row >= m_rows) {
                row = 0;
                ++column;
            }
        }
        m_items[i].cell = QPoint(column, row);
        used.insert({column, row});
        m_cells.insert(m_items[i].name, m_items[i].cell);
    }
}

void DesktopModel::setRows(int rows)
{
    rows = qMax(1, rows);
    if (rows == m_rows)
        return;
    m_rows = rows;
    reload();
}

int DesktopModel::find(const QString &name) const
{
    for (int i = 0; i < m_items.size(); ++i)
        if (m_items[i].name == name)
            return i;
    return -1;
}

void DesktopModel::saveLayout() const
{
    QJsonObject o;
    for (const Item &i : m_items)
        o.insert(i.name, QJsonArray{i.cell.x(), i.cell.y()});
    QDir().mkpath(QFileInfo(m_layoutFile).path());
    QSaveFile f(m_layoutFile);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(o).toJson());
        f.commit();
    }
}

bool DesktopModel::move(const QString &name, int column, int row)
{
    const int i = find(name);
    if (i < 0 || column < 0 || row < 0 || row >= m_rows)
        return false;
    for (const Item &other : std::as_const(m_items))
        if (other.cell == QPoint(column, row))
            return false;
    m_items[i].cell = QPoint(column, row);
    m_cells.insert(name, m_items[i].cell);
    saveLayout();
    Q_EMIT dataChanged(index(i), index(i), {ColumnRole, RowRole});
    return true;
}

bool DesktopModel::rename(const QString &name, const QString &newName)
{
    const int i = find(name);
    if (i < 0 || name == kHome || newName.isEmpty() || newName == QLatin1String(".") || newName == QLatin1String("..")
        || newName.contains(QLatin1Char('/')))
        return false;
    const QString target = m_dir + QLatin1Char('/') + newName;
    const QFileInfo t(target);
    if (t.exists() || t.isSymLink() || !QDir().rename(m_items[i].path, target))
        return false;
    m_cells.insert(newName, m_items[i].cell);
    m_cells.remove(name);
    reload();
    saveLayout();
    return true;
}

int DesktopModel::trash(const QStringList &names)
{
    // Qt cannot trash anything while the data directory is missing (a brand-new account, or a test).
    QDir().mkpath(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation));
    int done = 0;
    for (const QString &name : names) {
        const int i = find(name);
        if (i < 0 || name == kHome)
            continue;
        QFile file(m_items[i].path);
        if (file.moveToTrash()) {
            m_cells.remove(name);
            ++done;
        } else {
            qWarning("cannot move %s to the trash: %s", qPrintable(m_items[i].path), qPrintable(file.errorString()));
        }
    }
    reload();
    saveLayout();
    return done;
}

bool DesktopModel::open(const QString &name)
{
    const int i = find(name);
    if (i < 0 || m_items[i].untrusted)
        return false;
    const QString path = m_items[i].path;
    if (path.endsWith(QLatin1String(".desktop")))
        return QProcess::startDetached(QStringLiteral("gio"), {QStringLiteral("launch"), path});
    return QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

bool DesktopModel::allowLaunching(const QString &name)
{
    const int i = find(name);
    if (i < 0 || !m_items[i].untrusted)
        return false;
    QFile f(m_items[i].path);
    if (!f.setPermissions(f.permissions() | QFileDevice::ExeOwner | QFileDevice::ExeUser))
        return false;
    reload();
    return true;
}
