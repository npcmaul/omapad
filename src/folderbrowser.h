#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

class FolderBrowser : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString rootPath READ rootPath NOTIFY rootPathChanged)
    Q_PROPERTY(QString rootName READ rootName NOTIFY rootPathChanged)
    Q_PROPERTY(bool hasRoot READ hasRoot NOTIFY rootPathChanged)
    Q_PROPERTY(bool sidebarOpen READ sidebarOpen WRITE setSidebarOpen NOTIFY sidebarOpenChanged)
    Q_PROPERTY(int sidebarWidth READ sidebarWidth WRITE setSidebarWidth NOTIFY sidebarWidthChanged)
    Q_PROPERTY(QString viewMode READ viewMode WRITE setViewMode NOTIFY viewModeChanged)
    Q_PROPERTY(QString searchQuery READ searchQuery WRITE setSearchQuery NOTIFY searchQueryChanged)
    Q_PROPERTY(QString lastOpenFile READ lastOpenFile WRITE setLastOpenFile NOTIFY lastOpenFileChanged)
    Q_PROPERTY(QVariantList items READ items NOTIFY itemsChanged)
    Q_PROPERTY(QVariantList noteListItems READ noteListItems NOTIFY noteListItemsChanged)
    Q_PROPERTY(QVariantList folderChoices READ folderChoices NOTIFY itemsChanged)
    Q_PROPERTY(QVariantList workspaceFolders READ workspaceFolders NOTIFY rootPathChanged)
    Q_PROPERTY(QVariantList openTabs READ openTabs NOTIFY openTabsChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit FolderBrowser(QObject *parent = nullptr);
    ~FolderBrowser() override = default;

    QString rootPath() const { return m_rootPath; }
    QString rootName() const;
    bool hasRoot() const { return !m_rootPath.isEmpty(); }
    bool sidebarOpen() const { return m_sidebarOpen; }
    Q_INVOKABLE void setSidebarOpen(bool open);
    int sidebarWidth() const { return m_sidebarWidth; }
    Q_INVOKABLE void setSidebarWidth(int width);
    QString viewMode() const { return m_viewMode; }
    Q_INVOKABLE void setViewMode(const QString &mode);
    QString searchQuery() const { return m_searchQuery; }
    Q_INVOKABLE void setSearchQuery(const QString &query);
    QString lastOpenFile() const { return m_lastOpenFile; }
    Q_INVOKABLE void setLastOpenFile(const QString &path);
    QVariantList items() const { return m_items; }
    QVariantList noteListItems() const { return m_noteListItems; }
    QVariantList folderChoices() const { return m_folderChoices; }
    QVariantList workspaceFolders() const;
    QVariantList openTabs() const { return m_openTabs; }
    QString lastError() const { return m_lastError; }

    // Used by tests to isolate persistence from the user's config.
    void setPersistSettings(bool persist) { m_persistSettings = persist; }

    Q_INVOKABLE void setRootPath(const QString &path);
    Q_INVOKABLE void setRootUrl(const QUrl &url);
    Q_INVOKABLE bool addWorkspaceFolder(const QString &path);
    Q_INVOKABLE bool addWorkspaceFolderUrl(const QUrl &url);
    Q_INVOKABLE void removeWorkspaceFolder(const QString &path);
    Q_INVOKABLE void toggleFolderSection(const QString &path);
    Q_INVOKABLE void openTab(const QString &path);
    Q_INVOKABLE QString closeTab(const QString &path);
    Q_INVOKABLE void saveTabState(const QString &path, int cursorPos, qreal scrollY);
    Q_INVOKABLE QVariantMap tabState(const QString &path) const;
    Q_INVOKABLE void toggleSidebar();
    Q_INVOKABLE void toggleExpanded(const QString &dirPath);
    Q_INVOKABLE void setExpanded(const QString &dirPath, bool expanded);
    Q_INVOKABLE void togglePin(const QString &path);
    Q_INVOKABLE bool isPinned(const QString &path) const;
    Q_INVOKABLE void refresh();
    Q_INVOKABLE QUrl urlForPath(const QString &path) const;
    Q_INVOKABLE QString localPathFromUrl(const QUrl &url) const;
    Q_INVOKABLE QString newestNotePath() const;

    Q_INVOKABLE QString createNote(const QString &parentDir, const QString &name);
    Q_INVOKABLE QString createInstantNote(const QString &parentDir = {});
    Q_INVOKABLE QString openOrCreateWikiLink(const QString &pageName,
                                             const QString &currentFilePath = {});
    Q_INVOKABLE bool createFolder(const QString &parentDir, const QString &name);
    Q_INVOKABLE QString renameEntry(const QString &path, const QString &newName);
    Q_INVOKABLE QString moveEntry(const QString &sourcePath, const QString &targetDir);
    Q_INVOKABLE bool deleteEntry(const QString &path);
    Q_INVOKABLE void revealInFileManager(const QString &path) const;

    static bool isMarkdownFile(const QString &fileName);
    static bool isHiddenEntry(const QString &name);
    static QString defaultNotesDirectory();

signals:
    void rootPathChanged();
    void sidebarOpenChanged();
    void sidebarWidthChanged();
    void viewModeChanged();
    void searchQueryChanged();
    void lastOpenFileChanged();
    void itemsChanged();
    void noteListItemsChanged();
    void openTabsChanged();
    void lastErrorChanged();
    void entryMoved(const QString &oldPath, const QString &newPath, bool isDir);
    void entryDeleted(const QString &path, bool isDir);

private:
    struct NoteMeta {
        QString path;
        QString name;
        QString title;
        QString relativePath;
        QString parentPath;
        QString rootPath;
        qint64 modifiedMs = 0;
        bool pinned = false;
    };

    void loadSettings();
    void saveSettings() const;
    void setError(const QString &error);
    void clearError();
    bool isInsideRoot(const QString &path) const;
    QString normalizedTargetDir(const QString &dirPath) const;
    QString sanitizeEntryName(const QString &name) const;
    void rebuildAll();
    void rebuildNoteList();
    void collectEntries(const QString &dirPath, int depth, QVariantList &outItems,
                        QStringList &outDirs);
    void collectAllNotes(const QString &dirPath, QList<NoteMeta> &outNotes, int depth = 0) const;
    void collectFolderChoices(const QString &dirPath, int depth, QVariantList &outFolders);
    void resetWatchers(const QStringList &dirs);
    static QString readNoteTitle(const QString &path, const QString &fallbackName);
    static QString formatDateSubtitle(qint64 modifiedMs, const QString &relativeDir);
    static QString dateBucketLabel(qint64 modifiedMs);
    static QString findSnippet(const QString &path, const QString &query);
    void remapPinnedPath(const QString &oldPath, const QString &newPath, bool isDir);
    void removePinnedPath(const QString &path, bool isDir);

    QString m_rootPath;
    QStringList m_workspaceFolders;
    QSet<QString> m_collapsedFolders;
    QVariantList m_openTabs;
    bool m_sidebarOpen = true;
    int m_sidebarWidth = 264;
    QString m_viewMode = QStringLiteral("notes");
    QString m_searchQuery;
    QString m_lastOpenFile;
    QSet<QString> m_pinnedNotes;
    bool m_persistSettings = true;
    QSet<QString> m_expandedDirs;
    QVariantList m_items;
    QVariantList m_noteListItems;
    QList<NoteMeta> m_allNotes;
    QVariantList m_folderChoices;
    QString m_lastError;
    QFileSystemWatcher m_watcher;
    QTimer m_refreshTimer;
};
