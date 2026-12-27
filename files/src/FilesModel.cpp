// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#include "FilesModel.h"

#include <KCoreDirLister>
#include <KBookmark>
#include <KFilePlacesModel>
#include <KIO/ApplicationLauncherJob>
#include <KIO/BatchRenameJob>
#include <KIO/ListJob>
#include <KPropertiesDialog>
#include <KIO/CopyJob>
#include <KIO/DeleteJob>
#include <KIO/EmptyTrashJob>
#include <KIO/FileUndoManager>
#include <KIO/JobUiDelegateFactory>
#include <KIO/MkdirJob>
#include <KIO/OpenUrlJob>
#include <KIO/RestoreJob>
#include <KIO/StoredTransferJob>
#include <KJobUiDelegate>

#include <QClipboard>
#include <QCollator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QProcess>
#include <QMimeData>
#include <QStandardPaths>
#include <QStorageInfo>

#include <algorithm>

using Undo = KIO::FileUndoManager;

static const QString cutType = QStringLiteral("application/x-kde-cutselection");

FilesModel::FilesModel(QObject *parent)
    : QAbstractListModel(parent)
    , m_lister(new KCoreDirLister(this))
{
    m_places = new KFilePlacesModel(this);
    connect(m_places, &QAbstractItemModel::modelReset, this, &FilesModel::placesChanged);
    connect(m_places, &QAbstractItemModel::rowsInserted, this, &FilesModel::placesChanged);
    connect(m_places, &QAbstractItemModel::rowsRemoved, this, &FilesModel::placesChanged);
    connect(m_places, &QAbstractItemModel::dataChanged, this, &FilesModel::placesChanged);
    connect(m_places, &KFilePlacesModel::setupDone, this, [this](const QModelIndex &index, bool success) {
        emit placesChanged();
        if (success && index.row() == m_mounting)
            openUrl(m_places->url(index));
        m_mounting = -1;
    });
    connect(m_places, &KFilePlacesModel::errorMessage, this, &FilesModel::failed);
    // Changes arrive in bursts while files are copied; rebuild once per burst.
    m_rebuild.setSingleShot(true);
    m_rebuild.setInterval(30);
    connect(&m_rebuild, &QTimer::timeout, this, &FilesModel::rebuild);
    const auto later = [this] { if (!m_rebuild.isActive()) m_rebuild.start(); };
    connect(m_lister, &KCoreDirLister::itemsAdded, this, later);
    connect(m_lister, &KCoreDirLister::itemsDeleted, this, later);
    connect(m_lister, &KCoreDirLister::refreshItems, this, later);
    connect(m_lister, &KCoreDirLister::clear, this, later);
    connect(m_lister, &KCoreDirLister::completed, this, [this] { rebuild(); setLoading(false); });
    connect(m_lister, &KCoreDirLister::canceled, this, [this] { setLoading(false); });
    connect(m_lister, &KCoreDirLister::jobError, this, [this](KIO::Job *job) {
        setLoading(false);
        emit failed(job->errorString());
    });
    connect(Undo::self(), qOverload<bool>(&Undo::undoAvailable), this, &FilesModel::canUndoChanged);
}

int FilesModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_items.size();
}

QVariant FilesModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size())
        return {};
    const KFileItem &item = m_items.at(index.row());
    switch (role) {
    case NameRole: return item.text();
    case IconRole: return item.iconName();
    case IsDirRole: return item.isDir();
    case SizeRole: return item.isDir() ? QString() : QLocale().formattedDataSize(item.size());
    case ModifiedRole: return QLocale().toString(item.time(KFileItem::ModificationTime), QLocale::ShortFormat);
    case KindRole: return item.mimeComment();
    case SelectedRole: return m_selected.contains(item.url());
    case ThumbnailRole:
        // Pictures on this machine are their own thumbnail; very large ones keep the icon.
        return item.url().isLocalFile() && item.mimetype().startsWith(QLatin1String("image/")) && item.size() < 20 * 1024 * 1024
            ? item.url().toString() : QString();
    case HiddenRole: return item.isHidden();
    }
    return {};
}

QHash<int, QByteArray> FilesModel::roleNames() const
{
    return {{NameRole, "name"}, {IconRole, "iconName"}, {IsDirRole, "isDir"}, {SizeRole, "size"}, {ModifiedRole, "modified"},
            {KindRole, "kind"}, {SelectedRole, "selected"}, {ThumbnailRole, "thumbnail"}, {HiddenRole, "isHidden"}};
}

QUrl FilesModel::urlFromInput(const QString &input, const QUrl &base)
{
    QString text = input.trimmed();
    if (text.isEmpty())
        return base;
    if (text == QLatin1String("~") || text.startsWith(QLatin1String("~/")))
        text = QDir::homePath() + text.mid(1);
    if (text.startsWith(QLatin1Char('/')))
        return QUrl::fromLocalFile(QDir::cleanPath(text));
    if (text.startsWith(QLatin1String("file:")) || text.startsWith(QLatin1String("trash:")))
        return QUrl(text);
    if (!base.isLocalFile())
        return base;
    return QUrl::fromLocalFile(QDir::cleanPath(base.toLocalFile() + QLatin1Char('/') + text));
}

void FilesModel::openUrl(const QUrl &url)
{
    const QUrl next = url.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments);
    const QUrl target = next.path().isEmpty() ? url : next;
    if (!target.isValid() || target == m_url)
        return;
    if (m_url.isValid())
        m_back << m_url;
    m_forward.clear();
    load(target);
}

void FilesModel::back()
{
    if (m_back.isEmpty())
        return;
    m_forward << m_url;
    load(m_back.takeLast());
}

void FilesModel::forward()
{
    if (m_forward.isEmpty())
        return;
    m_back << m_url;
    load(m_forward.takeLast());
}

bool FilesModel::canUp() const
{
    return m_url.isValid() && m_url.path() != QLatin1String("/");
}

void FilesModel::up()
{
    if (!canUp())
        return;
    QUrl parent = m_url.adjusted(QUrl::RemoveFilename).adjusted(QUrl::StripTrailingSlash);
    if (parent.path().isEmpty())
        parent.setPath(QStringLiteral("/"));
    openUrl(parent);
}

void FilesModel::load(const QUrl &url)
{
    stopSearch();
    m_url = url;
    m_selected.clear();
    m_anchor = -1;
    beginResetModel();
    m_items.clear();
    endResetModel();
    if (!m_filter.isEmpty()) {
        m_filter.clear();
        emit filterChanged();
    }
    emit locationChanged();
    emit selectionChanged();
    emit contentChanged();
    setLoading(true);
    if (!m_lister->openUrl(url))
        setLoading(false);
}

void FilesModel::reload()
{
    if (!m_url.isValid())
        return;
    setLoading(true);
    m_lister->openUrl(m_url, KCoreDirLister::Reload);
}

void FilesModel::setLoading(bool loading)
{
    if (m_loading == loading)
        return;
    m_loading = loading;
    emit loadingChanged();
}

void FilesModel::setShowHidden(bool show)
{
    if (m_showHidden == show)
        return;
    m_showHidden = show;
    m_lister->setShowHiddenFiles(show);
    m_lister->emitChanges();
    rebuild();
    emit showHiddenChanged();
}

void FilesModel::setFilter(const QString &filter)
{
    if (m_filter == filter)
        return;
    m_filter = filter;
    rebuild();
    emit filterChanged();
}

void FilesModel::rebuild()
{
    m_rebuild.stop();
    KFileItemList items;
    const KFileItemList all = m_search.isEmpty() ? m_lister->items() : m_found;
    for (const KFileItem &item : all) {
        if (item.isHidden() && !m_showHidden)
            continue;
        if (!m_search.isEmpty() || m_filter.isEmpty() || item.text().contains(m_filter, Qt::CaseInsensitive))
            items << item;
    }
    // The C locale's collator knows neither numbers nor case.
    QCollator order(QLocale().language() == QLocale::C ? QLocale(QLocale::English, QLocale::UnitedStates) : QLocale());
    order.setNumericMode(true);
    order.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(items.begin(), items.end(), [&order](const KFileItem &a, const KFileItem &b) {
        if (a.isDir() != b.isDir())
            return a.isDir();
        return order.compare(a.text(), b.text()) < 0;
    });

    // What is no longer shown cannot stay selected, or a delete would reach files the user cannot see.
    QSet<QUrl> still;
    for (const KFileItem &item : std::as_const(items))
        if (m_selected.contains(item.url()))
            still << item.url();
    const bool lost = still.size() != m_selected.size();

    beginResetModel();
    m_items = items;
    m_selected = still;
    m_anchor = -1;
    endResetModel();
    emit contentChanged();
    if (lost)
        emit selectionChanged();
}

void FilesModel::activate(int row)
{
    if (row < 0 || row >= m_items.size())
        return;
    const KFileItem item = m_items.at(row);
    if (item.isDir()) {
        openUrl(item.url());
        return;
    }
    if (inTrash()) {
        emit failed(tr("Restore the file to open it."));
        return;
    }
    auto *job = new KIO::OpenUrlJob(item.url(), item.mimetype());
    job->setRunExecutables(false); // opening a folder's content never runs a program
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    job->start();
}

void FilesModel::activateSelection()
{
    QList<int> rows;
    for (int i = 0; i < m_items.size(); ++i)
        if (m_selected.contains(m_items.at(i).url()))
            rows << i;
    if (rows.size() == 1) {
        activate(rows.first());
        return;
    }
    for (int row : std::as_const(rows))
        if (!m_items.at(row).isDir())
            activate(row);
}

void FilesModel::select(int row, bool toggle, bool range)
{
    if (row < 0 || row >= m_items.size())
        return;
    const QUrl url = m_items.at(row).url();
    if (range && m_anchor >= 0) {
        if (!toggle)
            m_selected.clear();
        for (int i = std::min(row, m_anchor); i <= std::max(row, m_anchor); ++i)
            m_selected << m_items.at(i).url();
    } else {
        if (!toggle)
            m_selected.clear();
        if (toggle && m_selected.contains(url))
            m_selected.remove(url);
        else
            m_selected << url;
        m_anchor = row;
    }
    emit dataChanged(index(0), index(m_items.size() - 1), {SelectedRole});
    emit selectionChanged();
}

void FilesModel::selectAll()
{
    if (m_items.isEmpty())
        return;
    for (const KFileItem &item : std::as_const(m_items))
        m_selected << item.url();
    emit dataChanged(index(0), index(m_items.size() - 1), {SelectedRole});
    emit selectionChanged();
}

void FilesModel::clearSelection()
{
    if (m_selected.isEmpty())
        return;
    m_selected.clear();
    emit dataChanged(index(0), index(m_items.size() - 1), {SelectedRole});
    emit selectionChanged();
}

bool FilesModel::isSelected(int row) const
{
    return row >= 0 && row < m_items.size() && m_selected.contains(m_items.at(row).url());
}

QString FilesModel::nameAt(int row) const
{
    return row >= 0 && row < m_items.size() ? m_items.at(row).text() : QString();
}

int FilesModel::firstSelected() const
{
    for (int i = 0; i < m_items.size(); ++i)
        if (m_selected.contains(m_items.at(i).url()))
            return i;
    return -1;
}

QList<QUrl> FilesModel::selectedUrls() const
{
    QList<QUrl> urls;
    for (const KFileItem &item : m_items)
        if (m_selected.contains(item.url()))
            urls << item.url();
    return urls;
}

QString FilesModel::title() const
{
    if (inTrash() && !canUp())
        return tr("Trash");
    if (m_url.isLocalFile() && m_url.toLocalFile() == QDir::homePath())
        return tr("Home");
    const QString name = m_url.fileName();
    return name.isEmpty() ? QStringLiteral("/") : name;
}

QString FilesModel::location() const
{
    return m_url.isLocalFile() ? m_url.toLocalFile() : m_url.toString();
}

QVariantList FilesModel::crumbs() const
{
    QVariantList out;
    const auto add = [&out](const QString &name, const QUrl &url) {
        out << QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("url"), url}};
    };
    QString path = m_url.path();
    QString walked;
    const QString home = QDir::homePath();
    if (inTrash()) {
        add(tr("Trash"), QUrl(QStringLiteral("trash:/")));
    } else if (path == home || path.startsWith(home + QLatin1Char('/'))) {
        add(tr("Home"), QUrl::fromLocalFile(home));
        walked = home;
        path = path.mid(home.size());
    } else {
        add(QStringLiteral("/"), QUrl::fromLocalFile(QStringLiteral("/")));
    }
    const QStringList parts = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        walked += QLatin1Char('/') + part;
        QUrl url = m_url;
        url.setPath(walked);
        add(part, url);
    }
    return out;
}

QVariantList FilesModel::places() const
{
    QVariantList out;
    const auto add = [&out](const QString &name, const QString &icon, const QUrl &url, const QString &group) {
        out << QVariantMap{{QStringLiteral("name"), name}, {QStringLiteral("icon"), icon}, {QStringLiteral("url"), url},
                           {QStringLiteral("group"), group}};
    };
    const QString places = tr("Places");
    add(tr("Home"), QStringLiteral("user-home"), QUrl::fromLocalFile(QDir::homePath()), places);
    const struct { QStandardPaths::StandardLocation location; const char *icon; } folders[] = {
        {QStandardPaths::DesktopLocation, "user-desktop"},     {QStandardPaths::DocumentsLocation, "folder-documents"},
        {QStandardPaths::DownloadLocation, "folder-download"}, {QStandardPaths::MusicLocation, "folder-music"},
        {QStandardPaths::PicturesLocation, "folder-pictures"}, {QStandardPaths::MoviesLocation, "folder-videos"},
    };
    for (const auto &f : folders) {
        const QString path = QStandardPaths::writableLocation(f.location);
        if (path.isEmpty() || path == QDir::homePath() || !QDir(path).exists())
            continue;
        add(QDir(path).dirName(), QLatin1String(f.icon), QUrl::fromLocalFile(path), places);
    }
    add(tr("Trash"), QStringLiteral("user-trash"), QUrl(QStringLiteral("trash:/")), places);

    const QString devices = tr("Devices");
    add(tr("Computer"), QStringLiteral("drive-harddisk"), QUrl::fromLocalFile(QStringLiteral("/")), devices);
    QVariantList bookmarks;
    for (int row = 0; row < m_places->rowCount(); ++row) {
        const QModelIndex index = m_places->index(row, 0);
        if (m_places->isHidden(index))
            continue;
        const bool device = m_places->isDevice(index);
        if (!device && m_places->bookmarkForIndex(index).metaDataItem(QStringLiteral("isSystemItem")) == QLatin1String("true"))
            continue; // the standard entries are listed above
        const bool unmounted = device && m_places->setupNeeded(index);
        const QUrl url = unmounted ? QUrl() : m_places->url(index);
        if (device && url.toLocalFile() == QLatin1String("/"))
            continue;
        QVariantMap entry{{QStringLiteral("name"), m_places->text(index)},
                          {QStringLiteral("icon"), index.data(KFilePlacesModel::IconNameRole)},
                          {QStringLiteral("url"), url},
                          {QStringLiteral("group"), device ? devices : tr("Bookmarks")},
                          {QStringLiteral("row"), row},
                          {QStringLiteral("bookmark"), !device},
                          {QStringLiteral("unmounted"), unmounted},
                          {QStringLiteral("eject"), device && !unmounted
                               && (m_places->isTeardownAllowed(index) || m_places->isEjectAllowed(index))}};
        if (device)
            out << entry;
        else
            bookmarks << entry;
    }
    out << bookmarks;
    return out;
}

QUrl FilesModel::child(const QString &name) const
{
    QUrl url = m_url;
    const QString path = m_url.path();
    url.setPath(path.endsWith(QLatin1Char('/')) ? path + name : path + QLatin1Char('/') + name);
    return url;
}

bool FilesModel::validName(const QString &name)
{
    if (!name.isEmpty() && name != QLatin1String(".") && name != QLatin1String("..") && !name.contains(QLatin1Char('/')))
        return true;
    emit failed(tr("That name cannot be used."));
    return false;
}

// KIO's own dialogs ask about conflicts and report errors.
void FilesModel::prepare(KJob *job)
{
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    if (!m_search.isEmpty()) {
        connect(job, &KJob::result, this, [this, text = m_search]() {
            if (m_search == text)
                search(text);
        });
    }
}

void FilesModel::addBookmark(const QUrl &url)
{
    if (url.isValid())
        m_places->addPlace(nameOf(url), url, QStringLiteral("folder-bookmark"));
}

void FilesModel::removeBookmark(int row)
{
    const QModelIndex index = m_places->index(row, 0);
    if (index.isValid() && !m_places->isDevice(index))
        m_places->removePlace(index);
}

void FilesModel::mountPlace(int row)
{
    const QModelIndex index = m_places->index(row, 0);
    if (!index.isValid())
        return;
    m_mounting = row;
    m_places->requestSetup(index);
}

void FilesModel::ejectPlace(int row)
{
    const QModelIndex index = m_places->index(row, 0);
    if (!index.isValid())
        return;
    const QString mount = m_places->url(index).toLocalFile();
    if (!mount.isEmpty() && (m_url.toLocalFile() == mount || m_url.toLocalFile().startsWith(mount + QLatin1Char('/'))))
        openUrl(QUrl::fromLocalFile(QDir::homePath())); // do not keep it busy ourselves
    if (m_places->isEjectAllowed(index))
        m_places->requestEject(index);
    else
        m_places->requestTeardown(index);
}

void FilesModel::properties()
{
    KFileItemList items;
    for (const KFileItem &item : std::as_const(m_items))
        if (m_selected.contains(item.url()))
            items << item;
    if (items.isEmpty())
        KPropertiesDialog::showDialog(m_url, nullptr, false);
    else
        KPropertiesDialog::showDialog(items, nullptr, false);
}

void FilesModel::openWith()
{
    const QList<QUrl> urls = selectedUrls();
    if (urls.isEmpty() || inTrash())
        return;
    auto *job = new KIO::ApplicationLauncherJob; // without a service it asks which application
    job->setUrls(urls);
    job->setUiDelegate(KIO::createDefaultJobUiDelegate(KJobUiDelegate::AutoHandlingEnabled, nullptr));
    job->start();
}

void FilesModel::openTerminal()
{
    // the selected folder, else the current one
    QUrl url = m_url;
    const QList<QUrl> urls = selectedUrls();
    if (urls.size() == 1 && QFileInfo(urls.first().toLocalFile()).isDir())
        url = urls.first();
    if (!url.isLocalFile()) {
        emit failed(tr("A terminal can only be opened in a folder on this computer."));
        return;
    }
    for (const QString &name : {qEnvironmentVariable("TERMINAL"), QStringLiteral("x-terminal-emulator"),
                                QStringLiteral("konsole"), QStringLiteral("foot")}) {
        const QString exe = name.isEmpty() ? QString() : QStandardPaths::findExecutable(name);
        if (!exe.isEmpty() && QProcess::startDetached(exe, {}, url.toLocalFile()))
            return;
    }
    emit failed(tr("No terminal program was found."));
}

void FilesModel::batchRename(const QString &pattern)
{
    const QList<QUrl> urls = selectedUrls(); // in the order shown
    if (inTrash() || urls.size() < 2)
        return;
    QString name = pattern.contains(QLatin1Char('#')) ? pattern : pattern + QStringLiteral(" #");
    if (!validName(name))
        return;
    auto *job = KIO::batchRename(urls, name, 1, QLatin1Char('#'));
    Undo::self()->recordJob(Undo::BatchRename, urls, m_url, job);
    prepare(job);
}

QString FilesModel::nameOf(const QUrl &url)
{
    if (url.scheme() == QLatin1String("trash") && url.path().size() <= 1)
        return tr("Trash");
    const QString name = url.adjusted(QUrl::StripTrailingSlash).fileName();
    return name.isEmpty() ? url.toString(QUrl::PreferLocalFile) : name;
}

QUrl FilesModel::urlAt(int row) const
{
    return row >= 0 && row < m_items.size() ? m_items.at(row).url() : QUrl();
}

// Dragging a selected item takes the whole selection with it.
QString FilesModel::dragData(int row) const
{
    if (row < 0 || row >= m_items.size() || inTrash())
        return {};
    const QList<QUrl> urls = m_selected.contains(m_items.at(row).url()) ? selectedUrls() : QList<QUrl>{m_items.at(row).url()};
    QString data;
    for (const QUrl &url : urls)
        data += QString::fromLatin1(url.toEncoded()) + QStringLiteral("\r\n");
    return data;
}

// Ctrl copies and Shift moves; otherwise files move within a disk and are copied between disks.
void FilesModel::drop(const QList<QUrl> &urls, const QUrl &target)
{
    const QUrl into = target.adjusted(QUrl::StripTrailingSlash);
    QList<QUrl> sources;
    for (const QUrl &url : urls) {
        const QUrl folder = url.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);
        if (url.adjusted(QUrl::StripTrailingSlash) != into && folder != into)
            sources << url;
    }
    if (sources.isEmpty())
        return;
    if (into.scheme() == QLatin1String("trash")) {
        auto *job = KIO::trash(sources);
        Undo::self()->recordJob(Undo::Trash, sources, QUrl(QStringLiteral("trash:/")), job);
        prepare(job);
        return;
    }
    const Qt::KeyboardModifiers keys = QGuiApplication::queryKeyboardModifiers();
    bool move = keys & Qt::ShiftModifier;
    if (!(keys & (Qt::ShiftModifier | Qt::ControlModifier))) {
        move = into.isLocalFile();
        for (const QUrl &url : std::as_const(sources))
            move = move && url.isLocalFile()
                && QStorageInfo(url.adjusted(QUrl::RemoveFilename).toLocalFile()).device() == QStorageInfo(into.toLocalFile()).device();
    }
    KIO::CopyJob *job = move ? KIO::move(sources, into) : KIO::copy(sources, into);
    Undo::self()->recordCopyJob(job);
    prepare(job);
}

void FilesModel::stopSearch()
{
    if (m_searchJob)
        m_searchJob->kill();
    if (m_search.isEmpty())
        return;
    m_search.clear();
    m_found.clear();
    emit searchingChanged();
}

void FilesModel::search(const QString &text)
{
    if (text.isEmpty() || inTrash())
        return;
    stopSearch();
    m_search = text;
    emit searchingChanged();
    m_selected.clear();
    emit selectionChanged();
    rebuild();
    setLoading(true);
    KIO::ListJob *job = KIO::listRecursive(m_url, KIO::HideProgressInfo);
    m_searchJob = job;
    const QUrl base = m_url;
    connect(job, &KIO::ListJob::entries, this, [this, base](KIO::Job *, const KIO::UDSEntryList &entries) {
        for (const KIO::UDSEntry &entry : entries) {
            const QString path = entry.stringValue(KIO::UDSEntry::UDS_NAME); // relative to the folder
            const QString name = path.section(QLatin1Char('/'), -1);
            if (name == QLatin1String(".") || name == QLatin1String("..") || !name.contains(m_search, Qt::CaseInsensitive))
                continue;
            if (!m_showHidden && (path.startsWith(QLatin1Char('.')) || path.contains(QLatin1String("/."))))
                continue;
            if (m_found.size() < 2000) // enough to look through; narrow the text for more
                m_found << KFileItem(entry, base, false, true);
        }
        if (!m_rebuild.isActive())
            m_rebuild.start();
    });
    connect(job, &KJob::result, this, [this]() {
        setLoading(false);
        rebuild();
    });
}

void FilesModel::endSearch()
{
    if (m_search.isEmpty())
        return;
    stopSearch();
    setLoading(false);
    m_selected.clear();
    emit selectionChanged();
    rebuild();
}

QVariantMap FilesModel::preview() const
{
    const int row = firstSelected();
    if (row < 0 || m_selected.size() != 1)
        return {};
    const KFileItem &item = m_items.at(row);
    QVariantMap map{{QStringLiteral("name"), item.text()},
                    {QStringLiteral("icon"), item.iconName()},
                    {QStringLiteral("kind"), item.mimeComment()},
                    {QStringLiteral("size"), item.isDir() ? QString() : QLocale().formattedDataSize(item.size())},
                    {QStringLiteral("modified"), QLocale().toString(item.time(KFileItem::ModificationTime), QLocale::ShortFormat)},
                    {QStringLiteral("image"), data(index(row), ThumbnailRole)},
                    {QStringLiteral("text"), QString()}};
    // The first lines of a text file; only regular local files, so that nothing blocks.
    const QFileInfo info(item.url().toLocalFile());
    if (item.url().isLocalFile() && info.isFile() && item.determineMimeType().inherits(QStringLiteral("text/plain"))) {
        QFile file(info.filePath());
        if (file.open(QIODevice::ReadOnly))
            map[QStringLiteral("text")] = QString::fromUtf8(file.read(4096));
    }
    return map;
}

QVariantMap FilesModel::saveState() const
{
    return {{QStringLiteral("url"), m_url},
            {QStringLiteral("back"), QVariant::fromValue(m_back)},
            {QStringLiteral("forward"), QVariant::fromValue(m_forward)}};
}

void FilesModel::restoreState(const QVariantMap &state)
{
    m_back = state.value(QStringLiteral("back")).value<QList<QUrl>>();
    m_forward = state.value(QStringLiteral("forward")).value<QList<QUrl>>();
    load(state.value(QStringLiteral("url")).toUrl());
}

void FilesModel::newFolder(const QString &name)
{
    if (inTrash() || !validName(name))
        return;
    const QUrl url = child(name);
    auto *job = KIO::mkdir(url);
    Undo::self()->recordJob(Undo::Mkdir, {}, url, job);
    prepare(job);
}

void FilesModel::newTextFile(const QString &name)
{
    if (inTrash() || !validName(name))
        return;
    const QUrl url = child(name);
    // Without KIO::Overwrite an existing file is left alone and reported.
    auto *job = KIO::storedPut(QByteArray(), url, -1);
    Undo::self()->recordJob(Undo::Put, {}, url, job);
    prepare(job);
}

void FilesModel::rename(int row, const QString &name)
{
    if (inTrash() || row < 0 || row >= m_items.size() || !validName(name) || name == m_items.at(row).text())
        return;
    const QUrl from = m_items.at(row).url();
    QUrl to = from.adjusted(QUrl::RemoveFilename); // a search result may sit in a subfolder
    to.setPath(to.path() + name);
    auto *job = KIO::moveAs(from, to);
    Undo::self()->recordJob(Undo::Rename, {from}, to, job);
    prepare(job);
}

void FilesModel::toClipboard(bool cut)
{
    const QList<QUrl> urls = selectedUrls();
    if (urls.isEmpty() || inTrash())
        return;
    auto *mime = new QMimeData;
    mime->setUrls(urls);
    if (cut)
        mime->setData(cutType, "1");
    QGuiApplication::clipboard()->setMimeData(mime);
}

void FilesModel::paste()
{
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    if (inTrash() || !mime || !mime->hasUrls())
        return;
    const QList<QUrl> urls = mime->urls();
    const bool cut = mime->data(cutType) == "1";
    bool sameFolder = true;
    for (const QUrl &url : urls)
        sameFolder = sameFolder && url.adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash) == m_url;
    if (cut && sameFolder)
        return;
    KIO::CopyJob *job = cut ? KIO::move(urls, m_url) : KIO::copy(urls, m_url);
    if (sameFolder)
        job->setAutoRename(true); // a copy beside the original
    Undo::self()->recordCopyJob(job);
    prepare(job);
    if (cut) {
        connect(job, &KJob::result, this, [](KJob *done) {
            if (!done->error())
                QGuiApplication::clipboard()->clear();
        });
    }
}

void FilesModel::trash()
{
    const QList<QUrl> urls = selectedUrls();
    if (urls.isEmpty() || inTrash())
        return;
    auto *job = KIO::trash(urls);
    Undo::self()->recordJob(Undo::Trash, urls, QUrl(QStringLiteral("trash:/")), job);
    prepare(job);
}

// The window asks before calling this.
void FilesModel::deletePermanently()
{
    const QList<QUrl> urls = selectedUrls();
    if (!urls.isEmpty())
        prepare(KIO::del(urls));
}

void FilesModel::restore()
{
    const QList<QUrl> urls = selectedUrls();
    if (!urls.isEmpty() && inTrash())
        prepare(KIO::restoreFromTrash(urls));
}

void FilesModel::emptyTrash()
{
    prepare(KIO::emptyTrash());
}

bool FilesModel::canUndo() const
{
    return Undo::self()->isUndoAvailable();
}

void FilesModel::undo()
{
    if (canUndo())
        Undo::self()->undo();
}
