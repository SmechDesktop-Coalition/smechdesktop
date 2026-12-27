// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 Smech <andreiionutstefan.smech@gmail.com>, <smech@smech.xyz>
#pragma once

#include <KFileItem>

#include <QAbstractListModel>
#include <QSet>
#include <QPointer>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

class KCoreDirLister;
class KJob;
class KFilePlacesModel;
namespace KIO { class ListJob; }

// One folder (local or trash:/) with its selection and history. All file operations go through KIO.
class FilesModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QUrl url READ url NOTIFY locationChanged)
    Q_PROPERTY(QString title READ title NOTIFY locationChanged)
    Q_PROPERTY(QString location READ location NOTIFY locationChanged)
    Q_PROPERTY(QVariantList crumbs READ crumbs NOTIFY locationChanged)
    Q_PROPERTY(bool inTrash READ inTrash NOTIFY locationChanged)
    Q_PROPERTY(bool canBack READ canBack NOTIFY locationChanged)
    Q_PROPERTY(bool canForward READ canForward NOTIFY locationChanged)
    Q_PROPERTY(bool canUp READ canUp NOTIFY locationChanged)
    Q_PROPERTY(bool showHidden READ showHidden WRITE setShowHidden NOTIFY showHiddenChanged)
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int count READ count NOTIFY contentChanged)
    Q_PROPERTY(int selectionCount READ selectionCount NOTIFY selectionChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY canUndoChanged)
    Q_PROPERTY(QVariantList places READ places NOTIFY placesChanged)
    Q_PROPERTY(QString searching READ searching NOTIFY searchingChanged)

public:
    enum Role { NameRole = Qt::UserRole + 1, IconRole, IsDirRole, SizeRole, ModifiedRole, KindRole, SelectedRole, ThumbnailRole, HiddenRole };

    explicit FilesModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QUrl url() const { return m_url; }
    QString title() const;
    QString location() const;
    QVariantList crumbs() const;
    bool inTrash() const { return m_url.scheme() == QLatin1String("trash"); }
    bool canBack() const { return !m_back.isEmpty(); }
    bool canForward() const { return !m_forward.isEmpty(); }
    bool canUp() const;
    bool showHidden() const { return m_showHidden; }
    void setShowHidden(bool show);
    QString filter() const { return m_filter; }
    void setFilter(const QString &filter);
    int count() const { return m_items.size(); }
    int selectionCount() const { return m_selected.size(); }
    bool loading() const { return m_loading; }
    bool canUndo() const;
    QString searching() const { return m_search; }

    // A path, ~/path or URL as typed by the user.
    static QUrl urlFromInput(const QString &input, const QUrl &base);

    Q_INVOKABLE void openUrl(const QUrl &url);
    Q_INVOKABLE void openInput(const QString &input) { openUrl(urlFromInput(input, m_url)); }
    Q_INVOKABLE void back();
    Q_INVOKABLE void forward();
    Q_INVOKABLE void up();
    Q_INVOKABLE void reload();
    Q_INVOKABLE void activate(int row);
    Q_INVOKABLE void activateSelection();

    Q_INVOKABLE void select(int row, bool toggle, bool range);
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    Q_INVOKABLE bool isSelected(int row) const;
    Q_INVOKABLE QString nameAt(int row) const;
    Q_INVOKABLE int firstSelected() const;
    Q_INVOKABLE QVariantList places() const;
    // Bookmarks and devices are those of the KDE file dialogs; "row" is the one places() gave.
    Q_INVOKABLE void addBookmark(const QUrl &url);
    Q_INVOKABLE void removeBookmark(int row);
    Q_INVOKABLE void mountPlace(int row);   // and open it
    Q_INVOKABLE void ejectPlace(int row);

    Q_INVOKABLE void newFolder(const QString &name);
    Q_INVOKABLE void newTextFile(const QString &name);
    Q_INVOKABLE void rename(int row, const QString &name);
    Q_INVOKABLE void copy() { toClipboard(false); }
    Q_INVOKABLE void cut() { toClipboard(true); }
    Q_INVOKABLE void paste();
    Q_INVOKABLE void trash();
    Q_INVOKABLE void deletePermanently();
    Q_INVOKABLE void restore();
    Q_INVOKABLE void emptyTrash();
    Q_INVOKABLE void undo();

    // The selection, or the current folder when nothing is selected.
    Q_INVOKABLE void properties();
    Q_INVOKABLE void openWith();
    Q_INVOKABLE void openTerminal();
    // "#" in the pattern is replaced by a number; extensions are kept.
    Q_INVOKABLE void batchRename(const QString &pattern);
    // Drag and drop: the dragged files as a text/uri-list, and what happens where they land.
    Q_INVOKABLE QString dragData(int row) const;
    Q_INVOKABLE QUrl urlAt(int row) const;
    Q_INVOKABLE void drop(const QList<QUrl> &urls, const QUrl &target);
    // Names in this folder and below that contain the text.
    Q_INVOKABLE void search(const QString &text);
    Q_INVOKABLE void endSearch();
    Q_INVOKABLE QVariantMap preview() const;
    // Tabs keep their own place and history.
    Q_INVOKABLE QVariantMap saveState() const;
    Q_INVOKABLE void restoreState(const QVariantMap &state);
    Q_INVOKABLE static QString nameOf(const QUrl &url);

signals:
    void locationChanged();
    void showHiddenChanged();
    void filterChanged();
    void contentChanged();
    void selectionChanged();
    void loadingChanged();
    void canUndoChanged();
    void searchingChanged();
    void placesChanged();
    void failed(const QString &message);

private:
    void load(const QUrl &url);
    void rebuild();
    void setLoading(bool loading);
    void toClipboard(bool cut);
    QList<QUrl> selectedUrls() const;
    QUrl child(const QString &name) const;
    bool validName(const QString &name);
    void prepare(KJob *job);
    void stopSearch();
    void show(KFileItemList items);

    KCoreDirLister *m_lister;
    KFilePlacesModel *m_places;
    int m_mounting = -1;
    QTimer m_rebuild;
    KFileItemList m_items;
    QUrl m_url;
    QList<QUrl> m_back, m_forward;
    QSet<QUrl> m_selected;
    int m_anchor = -1;
    bool m_showHidden = false;
    bool m_loading = false;
    QString m_filter;
    QString m_search;                 // the text searched for; empty when showing a folder
    KFileItemList m_found;
    QPointer<KIO::ListJob> m_searchJob;
};
