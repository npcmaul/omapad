#include "folderbrowser.h"

#include <QDate>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>
#include <QVariantMap>
#include <algorithm>

namespace {
const QString SettingsRootKey = QStringLiteral("sidebar/rootPath");
const QString SettingsOpenKey = QStringLiteral("sidebar/open");
const QString SettingsWidthKey = QStringLiteral("sidebar/width");
const QString SettingsViewModeKey = QStringLiteral("sidebar/viewMode");
const QString SettingsPinnedKey = QStringLiteral("sidebar/pinnedNotes");
const QString SettingsLastFileKey = QStringLiteral("session/lastOpenFile");
const QString SettingsWorkspaceFoldersKey = QStringLiteral("workspace/folders");
const QString SettingsCollapsedFoldersKey = QStringLiteral("workspace/collapsedFolders");
const QString SettingsOpenTabsKey = QStringLiteral("session/openTabs");

bool isMarkdownExtension(const QString &suffix) {
    const QString lower = suffix.toLower();
    return lower == QLatin1String("md")
        || lower == QLatin1String("markdown")
        || lower == QLatin1String("mdx")
        || lower == QLatin1String("txt");
}
} // namespace

FolderBrowser::FolderBrowser(QObject *parent) : QObject(parent) {
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(150);
    connect(&m_refreshTimer, &QTimer::timeout, this, &FolderBrowser::rebuildAll);

    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, [this](const QString &) {
        m_refreshTimer.start();
    });

    loadSettings();
}

QString FolderBrowser::defaultNotesDirectory() {
    QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    if (docs.isEmpty())
        docs = QDir::home().filePath(QStringLiteral("Documents"));
    return QDir(docs).filePath(QStringLiteral("Scratchpad"));
}

QString FolderBrowser::rootName() const {
    if (m_rootPath.isEmpty())
        return QString();
    const QFileInfo info(m_rootPath);
    return info.fileName().isEmpty() ? m_rootPath : info.fileName();
}

void FolderBrowser::setSidebarOpen(bool open) {
    if (m_sidebarOpen == open)
        return;
    m_sidebarOpen = open;
    saveSettings();
    emit sidebarOpenChanged();
}

void FolderBrowser::setSidebarWidth(int width) {
    const int clamped = qBound(150, width, 560);
    if (m_sidebarWidth == clamped)
        return;
    m_sidebarWidth = clamped;
    saveSettings();
    emit sidebarWidthChanged();
}

void FolderBrowser::setViewMode(const QString &mode) {
    const QString normalized = mode == QLatin1String("folders")
        ? QStringLiteral("folders")
        : QStringLiteral("notes");
    if (m_viewMode == normalized)
        return;
    m_viewMode = normalized;
    saveSettings();
    emit viewModeChanged();
}

void FolderBrowser::setSearchQuery(const QString &query) {
    if (m_searchQuery == query)
        return;
    m_searchQuery = query;
    emit searchQueryChanged();
    rebuildNoteList();
}

void FolderBrowser::setLastOpenFile(const QString &path) {
    const QString clean = path.isEmpty() ? QString() : QFileInfo(path).canonicalFilePath();
    if (m_lastOpenFile == clean)
        return;
    m_lastOpenFile = clean;
    saveSettings();
    emit lastOpenFileChanged();
}

void FolderBrowser::toggleSidebar() {
    setSidebarOpen(!m_sidebarOpen);
}

void FolderBrowser::setRootUrl(const QUrl &url) {
    if (url.isLocalFile())
        setRootPath(url.toLocalFile());
}

void FolderBrowser::setRootPath(const QString &path) {
    clearError();
    if (path.trimmed().isEmpty())
        return;

    const QString local = QUrl(path).isLocalFile() ? QUrl(path).toLocalFile() : path;
    const QFileInfo info(local);
    if (!info.exists() || !info.isDir()) {
        setError(tr("Folder does not exist."));
        return;
    }

    const QString canonical = info.canonicalFilePath();
    if (canonical == m_rootPath)
        return;

    m_rootPath = canonical;
    if (!m_workspaceFolders.contains(m_rootPath))
        m_workspaceFolders.prepend(m_rootPath);
    m_expandedDirs.clear();
    m_expandedDirs.insert(m_rootPath);
    saveSettings();
    emit rootPathChanged();
    rebuildAll();
}

QVariantList FolderBrowser::workspaceFolders() const {
    QVariantList result;
    for (const QString &folder : std::as_const(m_workspaceFolders)) {
        const QFileInfo info(folder);
        QVariantMap map;
        map.insert(QStringLiteral("path"), folder);
        map.insert(QStringLiteral("name"), info.fileName().isEmpty() ? folder : info.fileName());
        result.append(map);
    }
    return result;
}

bool FolderBrowser::addWorkspaceFolderUrl(const QUrl &url) {
    return url.isLocalFile() && addWorkspaceFolder(url.toLocalFile());
}

bool FolderBrowser::addWorkspaceFolder(const QString &path) {
    clearError();
    if (path.trimmed().isEmpty())
        return false;

    const QString local = QUrl(path).isLocalFile() ? QUrl(path).toLocalFile() : path;
    const QFileInfo info(local);
    if (!info.exists() || !info.isDir()) {
        setError(tr("Folder does not exist."));
        return false;
    }

    const QString canonical = info.canonicalFilePath();
    if (m_rootPath.isEmpty())
        m_rootPath = canonical;
    if (m_workspaceFolders.contains(canonical)) {
        m_collapsedFolders.remove(canonical);
        rebuildNoteList();
        return true;
    }

    m_workspaceFolders.append(canonical);
    m_collapsedFolders.remove(canonical);
    saveSettings();
    emit rootPathChanged();
    rebuildAll();
    return true;
}

void FolderBrowser::removeWorkspaceFolder(const QString &path) {
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const QString key = canonical.isEmpty() ? path : canonical;
    if (!m_workspaceFolders.contains(key))
        return;

    m_workspaceFolders.removeAll(key);
    m_collapsedFolders.remove(key);
    if (m_rootPath == key)
        m_rootPath = m_workspaceFolders.isEmpty() ? QString() : m_workspaceFolders.first();
    saveSettings();
    emit rootPathChanged();
    rebuildAll();
}

void FolderBrowser::toggleFolderSection(const QString &path) {
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const QString key = canonical.isEmpty() ? path : canonical;
    if (m_collapsedFolders.contains(key))
        m_collapsedFolders.remove(key);
    else
        m_collapsedFolders.insert(key);
    saveSettings();
    rebuildNoteList();
}

void FolderBrowser::openTab(const QString &path) {
    if (path.isEmpty())
        return;
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const QString key = canonical.isEmpty() ? path : canonical;
    for (const QVariant &entry : std::as_const(m_openTabs)) {
        if (entry.toMap().value(QStringLiteral("path")).toString() == key)
            return;
    }

    const QFileInfo info(key);
    QVariantMap tab;
    tab.insert(QStringLiteral("path"), key);
    tab.insert(QStringLiteral("name"), info.fileName());
    tab.insert(QStringLiteral("title"), readNoteTitle(key, info.completeBaseName()));
    tab.insert(QStringLiteral("cursorPos"), 0);
    tab.insert(QStringLiteral("scrollY"), 0.0);
    m_openTabs.append(tab);
    saveSettings();
    emit openTabsChanged();
}

QString FolderBrowser::closeTab(const QString &path) {
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const QString key = canonical.isEmpty() ? path : canonical;
    int removedIndex = -1;
    for (int i = 0; i < m_openTabs.size(); ++i) {
        if (m_openTabs.at(i).toMap().value(QStringLiteral("path")).toString() == key) {
            removedIndex = i;
            break;
        }
    }
    if (removedIndex < 0)
        return QString();

    m_openTabs.removeAt(removedIndex);
    saveSettings();
    emit openTabsChanged();
    if (m_openTabs.isEmpty())
        return QString();
    const int nextIndex = qMin(removedIndex, int(m_openTabs.size()) - 1);
    return m_openTabs.at(nextIndex).toMap().value(QStringLiteral("path")).toString();
}

void FolderBrowser::saveTabState(const QString &path, int cursorPos, qreal scrollY) {
    if (path.isEmpty())
        return;
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const QString key = canonical.isEmpty() ? path : canonical;
    for (int i = 0; i < m_openTabs.size(); ++i) {
        QVariantMap tab = m_openTabs.at(i).toMap();
        if (tab.value(QStringLiteral("path")).toString() == key) {
            tab.insert(QStringLiteral("cursorPos"), qMax(0, cursorPos));
            tab.insert(QStringLiteral("scrollY"), qMax<qreal>(0.0, scrollY));
            m_openTabs[i] = tab;
            saveSettings();
            return;
        }
    }
}

QVariantMap FolderBrowser::tabState(const QString &path) const {
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const QString key = canonical.isEmpty() ? path : canonical;
    for (const QVariant &entry : std::as_const(m_openTabs)) {
        const QVariantMap tab = entry.toMap();
        if (tab.value(QStringLiteral("path")).toString() == key)
            return tab;
    }
    return {};
}

void FolderBrowser::toggleExpanded(const QString &dirPath) {
    setExpanded(dirPath, !m_expandedDirs.contains(dirPath));
}

void FolderBrowser::setExpanded(const QString &dirPath, bool expanded) {
    const QString canonical = QFileInfo(dirPath).canonicalFilePath();
    if (canonical.isEmpty() || !isInsideRoot(canonical))
        return;

    const bool changed = expanded ? !m_expandedDirs.contains(canonical)
                                  : m_expandedDirs.contains(canonical);
    if (!changed)
        return;

    if (expanded)
        m_expandedDirs.insert(canonical);
    else
        m_expandedDirs.remove(canonical);
    rebuildAll();
}

bool FolderBrowser::isPinned(const QString &path) const {
    const QString canonical = QFileInfo(path).canonicalFilePath();
    return m_pinnedNotes.contains(canonical.isEmpty() ? path : canonical);
}

void FolderBrowser::togglePin(const QString &path) {
    const QString canonical = QFileInfo(path).canonicalFilePath();
    const QString key = canonical.isEmpty() ? path : canonical;
    if (key.isEmpty())
        return;
    if (m_pinnedNotes.contains(key))
        m_pinnedNotes.remove(key);
    else
        m_pinnedNotes.insert(key);
    saveSettings();
    rebuildAll();
}

void FolderBrowser::refresh() {
    rebuildAll();
}

QUrl FolderBrowser::urlForPath(const QString &path) const {
    return QUrl::fromLocalFile(path);
}

QString FolderBrowser::localPathFromUrl(const QUrl &url) const {
    return url.isLocalFile() ? url.toLocalFile() : QString();
}

QString FolderBrowser::newestNotePath() const {
    if (m_allNotes.isEmpty())
        return QString();
    return m_allNotes.first().path;
}

bool FolderBrowser::isMarkdownFile(const QString &fileName) {
    return isMarkdownExtension(QFileInfo(fileName).suffix());
}

bool FolderBrowser::isHiddenEntry(const QString &name) {
    return name.startsWith(QLatin1Char('.'))
        || name == QLatin1String("node_modules")
        || name == QLatin1String("__pycache__");
}

QString FolderBrowser::sanitizeEntryName(const QString &name) const {
    QString trimmed = name.trimmed();
    if (trimmed.isEmpty() || trimmed == QLatin1String(".") || trimmed == QLatin1String(".."))
        return QString();
    if (trimmed.contains(QLatin1Char('/')) || trimmed.contains(QLatin1Char('\\')))
        return QString();
    return trimmed;
}

bool FolderBrowser::isInsideRoot(const QString &path) const {
    const QString cleanPath = QDir::cleanPath(path);
    for (const QString &folder : std::as_const(m_workspaceFolders)) {
        const QString cleanRoot = QDir::cleanPath(folder);
        if (cleanPath == cleanRoot || cleanPath.startsWith(cleanRoot + QLatin1Char('/')))
            return true;
    }
    if (!m_rootPath.isEmpty()) {
        const QString cleanRoot = QDir::cleanPath(m_rootPath);
        if (cleanPath == cleanRoot || cleanPath.startsWith(cleanRoot + QLatin1Char('/')))
            return true;
    }
    return false;
}

QString FolderBrowser::normalizedTargetDir(const QString &dirPath) const {
    if (m_rootPath.isEmpty())
        return QString();
    if (dirPath.trimmed().isEmpty())
        return m_rootPath;
    const QFileInfo info(dirPath);
    if (!info.exists() || !info.isDir())
        return QString();
    const QString canonical = info.canonicalFilePath();
    return isInsideRoot(canonical) ? canonical : QString();
}

QString FolderBrowser::createNote(const QString &parentDir, const QString &name) {
    clearError();
    const QString targetDir = normalizedTargetDir(parentDir);
    if (targetDir.isEmpty()) {
        setError(tr("Choose a folder first."));
        return QString();
    }

    QString cleanName = sanitizeEntryName(name);
    if (cleanName.isEmpty()) {
        setError(tr("Invalid note name."));
        return QString();
    }
    if (!isMarkdownFile(cleanName))
        cleanName += QStringLiteral(".md");

    const QString fullPath = QDir(targetDir).filePath(cleanName);
    if (QFileInfo::exists(fullPath)) {
        setError(tr("A file with that name already exists."));
        return QString();
    }

    QSaveFile file(fullPath);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        setError(tr("Could not create note."));
        return QString();
    }

    QString title = QFileInfo(cleanName).completeBaseName();
    title.replace(QLatin1Char('-'), QLatin1Char(' '));
    title.replace(QLatin1Char('_'), QLatin1Char(' '));
    const QByteArray initial = QStringLiteral("# %1\n\n").arg(title).toUtf8();
    if (file.write(initial) != initial.size() || !file.commit()) {
        setError(tr("Could not write note."));
        return QString();
    }

    m_expandedDirs.insert(targetDir);
    rebuildAll();
    return QFileInfo(fullPath).canonicalFilePath();
}

QString FolderBrowser::createInstantNote(const QString &parentDir) {
    clearError();
    const QString targetDir = normalizedTargetDir(parentDir);
    if (targetDir.isEmpty()) {
        setError(tr("Choose a folder first."));
        return QString();
    }

    const QString base = tr("Untitled");
    QString candidate = base + QStringLiteral(".md");
    int suffix = 2;
    while (QFileInfo::exists(QDir(targetDir).filePath(candidate)))
        candidate = QStringLiteral("%1 %2.md").arg(base).arg(suffix++);

    const QString fullPath = QDir(targetDir).filePath(candidate);
    QSaveFile file(fullPath);
    file.setDirectWriteFallback(false);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        setError(tr("Could not create note."));
        return QString();
    }
    const QByteArray initial = QByteArrayLiteral("# ");
    if (file.write(initial) != initial.size() || !file.commit()) {
        setError(tr("Could not write note."));
        return QString();
    }

    m_searchQuery.clear();
    emit searchQueryChanged();
    m_expandedDirs.insert(targetDir);
    rebuildAll();
    return QFileInfo(fullPath).canonicalFilePath();
}

QString FolderBrowser::openOrCreateWikiLink(const QString &pageName,
                                            const QString &currentFilePath) {
    clearError();
    QString page = pageName.trimmed();
    const int hashIndex = page.indexOf(QLatin1Char('#'));
    if (hashIndex >= 0)
        page = page.left(hashIndex).trimmed();
    const int pipeIndex = page.indexOf(QLatin1Char('|'));
    if (pipeIndex >= 0)
        page = page.left(pipeIndex).trimmed();

    page = sanitizeEntryName(page);
    if (page.isEmpty())
        return QString();

    const QString targetLower = page.toLower();
    // Search current directory first, then all known notes in the workspace.
    const QString currentDir = currentFilePath.isEmpty()
        ? m_rootPath
        : QFileInfo(currentFilePath).absolutePath();
    for (const NoteMeta &meta : std::as_const(m_allNotes)) {
        if (meta.parentPath == currentDir
            && QFileInfo(meta.name).completeBaseName().toLower() == targetLower) {
            return meta.path;
        }
    }
    for (const NoteMeta &meta : std::as_const(m_allNotes)) {
        if (QFileInfo(meta.name).completeBaseName().toLower() == targetLower)
            return meta.path;
    }

    const QString parentDir = isInsideRoot(currentDir) ? currentDir : m_rootPath;
    return createNote(parentDir, page);
}

bool FolderBrowser::createFolder(const QString &parentDir, const QString &name) {
    clearError();
    const QString targetDir = normalizedTargetDir(parentDir);
    if (targetDir.isEmpty()) {
        setError(tr("Choose a folder first."));
        return false;
    }

    const QString cleanName = sanitizeEntryName(name);
    if (cleanName.isEmpty()) {
        setError(tr("Invalid folder name."));
        return false;
    }

    QDir dir(targetDir);
    if (dir.exists(cleanName)) {
        setError(tr("A folder with that name already exists."));
        return false;
    }

    if (!dir.mkdir(cleanName)) {
        setError(tr("Could not create folder."));
        return false;
    }

    m_expandedDirs.insert(targetDir);
    m_expandedDirs.insert(QFileInfo(dir.filePath(cleanName)).canonicalFilePath());
    rebuildAll();
    return true;
}

QString FolderBrowser::renameEntry(const QString &path, const QString &newName) {
    clearError();
    const QFileInfo info(path);
    if (!info.exists()) {
        setError(tr("Item does not exist."));
        return QString();
    }

    const QString canonical = info.canonicalFilePath();
    if (!isInsideRoot(canonical) || canonical == m_rootPath) {
        setError(tr("Cannot rename this item."));
        return QString();
    }

    QString cleanName = sanitizeEntryName(newName);
    if (cleanName.isEmpty()) {
        setError(tr("Invalid name."));
        return QString();
    }
    if (!info.isDir() && isMarkdownFile(info.fileName()) && !isMarkdownFile(cleanName))
        cleanName += QStringLiteral(".md");

    const QString newPath = QDir(info.absolutePath()).filePath(cleanName);
    if (newPath == canonical)
        return canonical;
    if (QFileInfo::exists(newPath)) {
        setError(tr("An item with that name already exists."));
        return QString();
    }

    if (!QFile::rename(canonical, newPath)) {
        setError(tr("Could not rename item."));
        return QString();
    }

    const bool isDir = info.isDir();
    if (isDir) {
        QSet<QString> updated;
        for (const QString &expanded : std::as_const(m_expandedDirs)) {
            if (expanded == canonical)
                updated.insert(newPath);
            else if (expanded.startsWith(canonical + QLatin1Char('/')))
                updated.insert(newPath + expanded.mid(canonical.size()));
            else
                updated.insert(expanded);
        }
        m_expandedDirs = updated;
    }
    remapPinnedPath(canonical, newPath, isDir);
    bool tabsChanged = false;
    for (int i = 0; i < m_openTabs.size(); ++i) {
        QVariantMap tab = m_openTabs.at(i).toMap();
        const QString tabPath = tab.value(QStringLiteral("path")).toString();
        if (!isDir && tabPath == canonical) {
            const QFileInfo newInfo(newPath);
            tab.insert(QStringLiteral("path"), newPath);
            tab.insert(QStringLiteral("name"), newInfo.fileName());
            tab.insert(QStringLiteral("title"), newInfo.completeBaseName());
            m_openTabs[i] = tab;
            tabsChanged = true;
        } else if (isDir && tabPath.startsWith(canonical + QLatin1Char('/'))) {
            const QString updatedPath = newPath + tabPath.mid(canonical.size());
            const QFileInfo updatedInfo(updatedPath);
            tab.insert(QStringLiteral("path"), updatedPath);
            tab.insert(QStringLiteral("name"), updatedInfo.fileName());
            tab.insert(QStringLiteral("title"), updatedInfo.completeBaseName());
            m_openTabs[i] = tab;
            tabsChanged = true;
        }
    }
    saveSettings();

    rebuildAll();
    if (tabsChanged)
        emit openTabsChanged();
    emit entryMoved(canonical, newPath, isDir);
    return newPath;
}

QString FolderBrowser::moveEntry(const QString &sourcePath, const QString &targetDir) {
    clearError();
    const QFileInfo sourceInfo(sourcePath);
    if (!sourceInfo.exists()) {
        setError(tr("Item does not exist."));
        return QString();
    }

    const QString canonicalSource = sourceInfo.canonicalFilePath();
    const QString canonicalTarget = normalizedTargetDir(targetDir);
    if (!isInsideRoot(canonicalSource) || canonicalSource == m_rootPath || canonicalTarget.isEmpty()) {
        setError(tr("Cannot move this item there."));
        return QString();
    }

    const bool isDir = sourceInfo.isDir();
    if (isDir && (canonicalTarget == canonicalSource
                  || canonicalTarget.startsWith(canonicalSource + QLatin1Char('/')))) {
        setError(tr("Cannot move a folder into itself."));
        return QString();
    }

    const QString newPath = QDir(canonicalTarget).filePath(sourceInfo.fileName());
    if (newPath == canonicalSource)
        return canonicalSource;
    if (QFileInfo::exists(newPath)) {
        setError(tr("An item with that name already exists in the destination folder."));
        return QString();
    }

    if (!QFile::rename(canonicalSource, newPath)) {
        setError(tr("Could not move item."));
        return QString();
    }

    m_expandedDirs.insert(canonicalTarget);
    if (isDir) {
        QSet<QString> updated;
        for (const QString &expanded : std::as_const(m_expandedDirs)) {
            if (expanded == canonicalSource)
                updated.insert(newPath);
            else if (expanded.startsWith(canonicalSource + QLatin1Char('/')))
                updated.insert(newPath + expanded.mid(canonicalSource.size()));
            else
                updated.insert(expanded);
        }
        m_expandedDirs = updated;
    }
    remapPinnedPath(canonicalSource, newPath, isDir);
    bool moveTabsChanged = false;
    for (int i = 0; i < m_openTabs.size(); ++i) {
        QVariantMap tab = m_openTabs.at(i).toMap();
        const QString tabPath = tab.value(QStringLiteral("path")).toString();
        if (!isDir && tabPath == canonicalSource) {
            const QFileInfo newInfo(newPath);
            tab.insert(QStringLiteral("path"), newPath);
            tab.insert(QStringLiteral("name"), newInfo.fileName());
            tab.insert(QStringLiteral("title"), newInfo.completeBaseName());
            m_openTabs[i] = tab;
            moveTabsChanged = true;
        } else if (isDir && tabPath.startsWith(canonicalSource + QLatin1Char('/'))) {
            const QString updatedPath = newPath + tabPath.mid(canonicalSource.size());
            const QFileInfo updatedInfo(updatedPath);
            tab.insert(QStringLiteral("path"), updatedPath);
            tab.insert(QStringLiteral("name"), updatedInfo.fileName());
            tab.insert(QStringLiteral("title"), updatedInfo.completeBaseName());
            m_openTabs[i] = tab;
            moveTabsChanged = true;
        }
    }
    saveSettings();

    rebuildAll();
    if (moveTabsChanged)
        emit openTabsChanged();
    emit entryMoved(canonicalSource, newPath, isDir);
    return newPath;
}

bool FolderBrowser::deleteEntry(const QString &path) {
    clearError();
    const QFileInfo info(path);
    if (!info.exists()) {
        setError(tr("Item does not exist."));
        return false;
    }

    const QString canonical = info.canonicalFilePath();
    if (!isInsideRoot(canonical) || canonical == m_rootPath) {
        setError(tr("Cannot delete this item."));
        return false;
    }

    const bool isDir = info.isDir();
    if (!QFile::moveToTrash(canonical)) {
        setError(tr("Could not move item to trash."));
        return false;
    }

    removePinnedPath(canonical, isDir);
    saveSettings();
    rebuildAll();
    emit entryDeleted(canonical, isDir);
    return true;
}

void FolderBrowser::revealInFileManager(const QString &path) const {
    const QFileInfo info(path);
    const QString dir = info.isDir() ? info.canonicalFilePath() : info.absolutePath();
    if (!dir.isEmpty())
        QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
}

void FolderBrowser::loadSettings() {
    if (!m_persistSettings)
        return;

    QSettings settings;
    m_sidebarOpen = settings.value(SettingsOpenKey, true).toBool();
    m_sidebarWidth = qBound(190, settings.value(SettingsWidthKey, 264).toInt(), 460);
    const QString mode = settings.value(SettingsViewModeKey, QStringLiteral("notes")).toString();
    m_viewMode = mode == QLatin1String("folders") ? QStringLiteral("folders")
                                                  : QStringLiteral("notes");
    m_lastOpenFile = settings.value(SettingsLastFileKey).toString();
    const QStringList pins = settings.value(SettingsPinnedKey).toStringList();
    m_pinnedNotes = QSet<QString>(pins.begin(), pins.end());

    QString savedRoot = settings.value(SettingsRootKey).toString();
    if (savedRoot.isEmpty() || !QFileInfo(savedRoot).isDir()) {
        const QString fallback = defaultNotesDirectory();
        QDir().mkpath(fallback);
        savedRoot = fallback;
        settings.setValue(SettingsRootKey, savedRoot);
    }

    if (QFileInfo(savedRoot).isDir())
        m_rootPath = QFileInfo(savedRoot).canonicalFilePath();

    const QStringList savedFolders = settings.value(SettingsWorkspaceFoldersKey).toStringList();
    for (const QString &folder : savedFolders) {
        if (QFileInfo(folder).isDir()) {
            const QString canonical = QFileInfo(folder).canonicalFilePath();
            if (!m_workspaceFolders.contains(canonical))
                m_workspaceFolders.append(canonical);
        }
    }
    if (!m_rootPath.isEmpty() && !m_workspaceFolders.contains(m_rootPath))
        m_workspaceFolders.prepend(m_rootPath);

    const QStringList collapsed = settings.value(SettingsCollapsedFoldersKey).toStringList();
    m_collapsedFolders = QSet<QString>(collapsed.begin(), collapsed.end());

    const QStringList savedTabs = settings.value(SettingsOpenTabsKey).toStringList();
    for (const QString &tabPath : savedTabs) {
        if (QFileInfo::exists(tabPath)) {
            const QFileInfo info(tabPath);
            const QString canonical = info.canonicalFilePath();
            QVariantMap tab;
            tab.insert(QStringLiteral("path"), canonical);
            tab.insert(QStringLiteral("name"), info.fileName());
            tab.insert(QStringLiteral("title"), readNoteTitle(canonical, info.completeBaseName()));
            tab.insert(QStringLiteral("cursorPos"), 0);
            tab.insert(QStringLiteral("scrollY"), 0.0);
            m_openTabs.append(tab);
        }
    }

    if (!m_rootPath.isEmpty()) {
        m_expandedDirs.insert(m_rootPath);
        rebuildAll();
    }
}

void FolderBrowser::saveSettings() const {
    if (!m_persistSettings)
        return;
    QSettings settings;
    settings.setValue(SettingsOpenKey, m_sidebarOpen);
    settings.setValue(SettingsWidthKey, m_sidebarWidth);
    settings.setValue(SettingsViewModeKey, m_viewMode);
    settings.setValue(SettingsRootKey, m_rootPath);
    settings.setValue(SettingsWorkspaceFoldersKey, m_workspaceFolders);
    settings.setValue(SettingsCollapsedFoldersKey, QStringList(m_collapsedFolders.values()));
    QStringList tabPaths;
    for (const QVariant &entry : std::as_const(m_openTabs))
        tabPaths.append(entry.toMap().value(QStringLiteral("path")).toString());
    settings.setValue(SettingsOpenTabsKey, tabPaths);
    settings.setValue(SettingsLastFileKey, m_lastOpenFile);
    settings.setValue(SettingsPinnedKey, QStringList(m_pinnedNotes.values()));
}

void FolderBrowser::setError(const QString &error) {
    if (m_lastError == error)
        return;
    m_lastError = error;
    emit lastErrorChanged();
}

void FolderBrowser::clearError() {
    setError(QString());
}

void FolderBrowser::rebuildAll() {
    QVariantList nextItems;
    QVariantList nextFolders;
    QStringList watchedDirs;
    QList<NoteMeta> nextNotes;

    for (const QString &folder : std::as_const(m_workspaceFolders)) {
        if (!QFileInfo(folder).isDir())
            continue;
        watchedDirs.append(folder);
        QVariantMap folderChoice;
        folderChoice.insert(QStringLiteral("path"), folder);
        folderChoice.insert(QStringLiteral("label"), QFileInfo(folder).fileName());
        nextFolders.append(folderChoice);

        const qsizetype beforeCount = nextNotes.size();
        collectAllNotes(folder, nextNotes, 0);
        for (qsizetype i = beforeCount; i < nextNotes.size(); ++i)
            nextNotes[i].rootPath = folder;
        collectFolderChoices(folder, 1, nextFolders);
    }
    if (!m_rootPath.isEmpty() && QFileInfo(m_rootPath).isDir())
        collectEntries(m_rootPath, 0, nextItems, watchedDirs);

    std::sort(nextNotes.begin(), nextNotes.end(),
              [](const NoteMeta &a, const NoteMeta &b) {
        return a.modifiedMs > b.modifiedMs;
    });

    m_items = nextItems;
    m_folderChoices = nextFolders;
    m_allNotes = nextNotes;
    resetWatchers(watchedDirs);
    emit itemsChanged();
    rebuildNoteList();
}

void FolderBrowser::rebuildNoteList() {
    QVariantList rows;
    const QString query = m_searchQuery.trimmed().toLower();

    if (!query.isEmpty()) {
        for (const NoteMeta &meta : std::as_const(m_allNotes)) {
            const bool titleMatch = meta.title.toLower().contains(query)
                || meta.name.toLower().contains(query);
            const QString snippet = findSnippet(meta.path, query);
            if (!titleMatch && snippet.isEmpty())
                continue;

            const QString relDir = QFileInfo(meta.relativePath).path();
            const QString subtitle = !snippet.isEmpty()
                ? snippet
                : formatDateSubtitle(meta.modifiedMs,
                                     relDir == QLatin1String(".") ? QString() : relDir);
            QVariantMap row;
            row.insert(QStringLiteral("isHeader"), false);
            row.insert(QStringLiteral("path"), meta.path);
            row.insert(QStringLiteral("name"), meta.name);
            row.insert(QStringLiteral("title"), meta.title);
            row.insert(QStringLiteral("subtitle"), subtitle);
            row.insert(QStringLiteral("relativePath"), meta.relativePath);
            row.insert(QStringLiteral("parentPath"), meta.parentPath);
            row.insert(QStringLiteral("pinned"), meta.pinned);
            rows.append(row);
        }
        m_noteListItems = rows;
        emit noteListItemsChanged();
        return;
    }

    // Pinned section first, then date buckets matching Scratchpad's UX.
    bool addedPinnedHeader = false;
    for (const NoteMeta &meta : std::as_const(m_allNotes)) {
        if (!meta.pinned)
            continue;
        if (!addedPinnedHeader) {
            QVariantMap header;
            header.insert(QStringLiteral("isHeader"), true);
            header.insert(QStringLiteral("label"), tr("Pinned"));
            rows.append(header);
            addedPinnedHeader = true;
        }
        const QString relDir = QFileInfo(meta.relativePath).path();
        QVariantMap row;
        row.insert(QStringLiteral("isHeader"), false);
        row.insert(QStringLiteral("path"), meta.path);
        row.insert(QStringLiteral("name"), meta.name);
        row.insert(QStringLiteral("title"), meta.title);
        row.insert(QStringLiteral("subtitle"),
                   formatDateSubtitle(meta.modifiedMs,
                                      relDir == QLatin1String(".") ? QString() : relDir));
        row.insert(QStringLiteral("relativePath"), meta.relativePath);
        row.insert(QStringLiteral("parentPath"), meta.parentPath);
        row.insert(QStringLiteral("pinned"), true);
        rows.append(row);
    }

    // Multi-root workspace mode (2+ folders): show each folder as a clean
    // collapsible section header with its notes underneath.
    if (m_workspaceFolders.size() >= 2) {
        for (const QString &folder : std::as_const(m_workspaceFolders)) {
            if (!QFileInfo(folder).isDir())
                continue;
            QList<NoteMeta> folderNotes;
            for (const NoteMeta &meta : std::as_const(m_allNotes)) {
                if (!meta.pinned && meta.rootPath == folder)
                    folderNotes.append(meta);
            }
            const bool expanded = !m_collapsedFolders.contains(folder);
            const QFileInfo folderInfo(folder);
            QVariantMap header;
            header.insert(QStringLiteral("isHeader"), true);
            header.insert(QStringLiteral("isFolderHeader"), true);
            header.insert(QStringLiteral("folderPath"), folder);
            header.insert(QStringLiteral("expanded"), expanded);
            header.insert(QStringLiteral("count"), folderNotes.size());
            header.insert(QStringLiteral("label"),
                          folderInfo.fileName().isEmpty() ? folder : folderInfo.fileName());
            rows.append(header);

            if (!expanded)
                continue;
            for (const NoteMeta &meta : std::as_const(folderNotes)) {
                const QString relDir = QFileInfo(meta.relativePath).path();
                QVariantMap row;
                row.insert(QStringLiteral("isHeader"), false);
                row.insert(QStringLiteral("path"), meta.path);
                row.insert(QStringLiteral("name"), meta.name);
                row.insert(QStringLiteral("title"), meta.title);
                row.insert(QStringLiteral("subtitle"),
                           formatDateSubtitle(meta.modifiedMs,
                                              relDir == QLatin1String(".") ? QString() : relDir));
                row.insert(QStringLiteral("relativePath"), meta.relativePath);
                row.insert(QStringLiteral("parentPath"), meta.parentPath);
                row.insert(QStringLiteral("pinned"), false);
                rows.append(row);
            }
        }

        m_noteListItems = rows;
        emit noteListItemsChanged();
        return;
    }

    QString lastBucket;
    for (const NoteMeta &meta : std::as_const(m_allNotes)) {
        if (meta.pinned)
            continue;
        const QString bucket = dateBucketLabel(meta.modifiedMs);
        if (bucket != lastBucket) {
            QVariantMap header;
            header.insert(QStringLiteral("isHeader"), true);
            header.insert(QStringLiteral("label"), bucket);
            rows.append(header);
            lastBucket = bucket;
        }
        const QString relDir = QFileInfo(meta.relativePath).path();
        QVariantMap row;
        row.insert(QStringLiteral("isHeader"), false);
        row.insert(QStringLiteral("path"), meta.path);
        row.insert(QStringLiteral("name"), meta.name);
        row.insert(QStringLiteral("title"), meta.title);
        row.insert(QStringLiteral("subtitle"),
                   formatDateSubtitle(meta.modifiedMs,
                                      relDir == QLatin1String(".") ? QString() : relDir));
        row.insert(QStringLiteral("relativePath"), meta.relativePath);
        row.insert(QStringLiteral("parentPath"), meta.parentPath);
        row.insert(QStringLiteral("pinned"), false);
        rows.append(row);
    }

    m_noteListItems = rows;
    emit noteListItemsChanged();
}

void FolderBrowser::collectEntries(const QString &dirPath, int depth, QVariantList &outItems,
                                   QStringList &outDirs) {
    outDirs.append(dirPath);
    QDir dir(dirPath);
    const QFileInfoList entries = dir.entryInfoList(
        QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);

    for (const QFileInfo &entry : entries) {
        const QString name = entry.fileName();
        if (isHiddenEntry(name))
            continue;

        const bool isDir = entry.isDir();
        if (!isDir && !isMarkdownFile(name))
            continue;

        const QString canonical = entry.canonicalFilePath().isEmpty()
            ? entry.absoluteFilePath()
            : entry.canonicalFilePath();
        const bool expanded = isDir && m_expandedDirs.contains(canonical);

        QVariantMap item;
        item.insert(QStringLiteral("path"), canonical);
        item.insert(QStringLiteral("name"), name);
        item.insert(QStringLiteral("title"), isDir ? name : readNoteTitle(canonical, entry.completeBaseName()));
        item.insert(QStringLiteral("relativePath"), QDir(m_rootPath).relativeFilePath(canonical));
        item.insert(QStringLiteral("parentPath"), entry.absolutePath());
        item.insert(QStringLiteral("isDir"), isDir);
        item.insert(QStringLiteral("depth"), depth);
        item.insert(QStringLiteral("expanded"), expanded);
        item.insert(QStringLiteral("pinned"), !isDir && m_pinnedNotes.contains(canonical));
        outItems.append(item);

        if (isDir && expanded)
            collectEntries(canonical, depth + 1, outItems, outDirs);
    }
}

void FolderBrowser::collectAllNotes(const QString &dirPath, QList<NoteMeta> &outNotes,
                                    int depth) const {
    if (depth > 8)
        return;

    QDir dir(dirPath);
    const QFileInfoList entries = dir.entryInfoList(
        QDir::AllDirs | QDir::Files | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);

    for (const QFileInfo &entry : entries) {
        const QString name = entry.fileName();
        if (isHiddenEntry(name))
            continue;
        if (entry.isDir()) {
            collectAllNotes(entry.canonicalFilePath().isEmpty()
                                ? entry.absoluteFilePath()
                                : entry.canonicalFilePath(),
                            outNotes, depth + 1);
            continue;
        }
        if (!isMarkdownFile(name))
            continue;

        const QString canonical = entry.canonicalFilePath().isEmpty()
            ? entry.absoluteFilePath()
            : entry.canonicalFilePath();
        NoteMeta meta;
        meta.path = canonical;
        meta.name = name;
        meta.title = readNoteTitle(canonical, entry.completeBaseName());
        meta.relativePath = QDir(m_rootPath).relativeFilePath(canonical);
        meta.parentPath = entry.absolutePath();
        meta.modifiedMs = entry.lastModified().toMSecsSinceEpoch();
        meta.pinned = m_pinnedNotes.contains(canonical);
        outNotes.append(meta);
    }
}

void FolderBrowser::collectFolderChoices(const QString &dirPath, int depth,
                                         QVariantList &outFolders) {
    if (depth > 8)
        return;

    QDir dir(dirPath);
    const QFileInfoList subdirs = dir.entryInfoList(
        QDir::Dirs | QDir::NoDotAndDotDot,
        QDir::Name | QDir::IgnoreCase);

    for (const QFileInfo &entry : subdirs) {
        if (isHiddenEntry(entry.fileName()))
            continue;
        const QString canonical = entry.canonicalFilePath().isEmpty()
            ? entry.absoluteFilePath()
            : entry.canonicalFilePath();
        QVariantMap choice;
        choice.insert(QStringLiteral("path"), canonical);
        choice.insert(QStringLiteral("label"), QDir(m_rootPath).relativeFilePath(canonical));
        outFolders.append(choice);
        collectFolderChoices(canonical, depth + 1, outFolders);
    }
}

void FolderBrowser::resetWatchers(const QStringList &dirs) {
    const QStringList existing = m_watcher.directories();
    if (!existing.isEmpty())
        m_watcher.removePaths(existing);
    if (!dirs.isEmpty())
        m_watcher.addPaths(dirs);
}

QString FolderBrowser::readNoteTitle(const QString &path, const QString &fallbackName) {
    const QString stem = QFileInfo(path).completeBaseName();
    return stem.isEmpty() ? fallbackName : stem;
}

QString FolderBrowser::dateBucketLabel(qint64 modifiedMs) {
    const QDate today = QDate::currentDate();
    const QDate date = QDateTime::fromMSecsSinceEpoch(modifiedMs).date();
    const qint64 days = date.daysTo(today);
    if (days <= 0)
        return tr("Today");
    if (days == 1)
        return tr("Yesterday");
    if (days <= 7)
        return tr("Previous 7 Days");
    if (days <= 30)
        return tr("Previous 30 Days");
    return tr("Older");
}

QString FolderBrowser::formatDateSubtitle(qint64 modifiedMs, const QString &) {
    const QDateTime dt = QDateTime::fromMSecsSinceEpoch(modifiedMs);
    const qint64 days = dt.date().daysTo(QDate::currentDate());
    if (days <= 1)
        return dt.toString(QStringLiteral("HH:mm"));
    if (days <= 7)
        return dt.toString(QStringLiteral("dddd"));
    return dt.toString(QStringLiteral("d MMMM"));
}

QString FolderBrowser::findSnippet(const QString &path, const QString &query) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return QString();
    QTextStream in(&file);
    int linesRead = 0;
    while (!in.atEnd() && linesRead < 400) {
        const QString line = in.readLine().trimmed();
        ++linesRead;
        if (line.toLower().contains(query))
            return line.left(90);
    }
    return QString();
}

void FolderBrowser::remapPinnedPath(const QString &oldPath, const QString &newPath, bool isDir) {
    QSet<QString> updated;
    for (const QString &pin : std::as_const(m_pinnedNotes)) {
        if (pin == oldPath)
            updated.insert(newPath);
        else if (isDir && pin.startsWith(oldPath + QLatin1Char('/')))
            updated.insert(newPath + pin.mid(oldPath.size()));
        else
            updated.insert(pin);
    }
    m_pinnedNotes = updated;
}

void FolderBrowser::removePinnedPath(const QString &path, bool isDir) {
    QSet<QString> updated;
    for (const QString &pin : std::as_const(m_pinnedNotes)) {
        if (pin == path)
            continue;
        if (isDir && pin.startsWith(path + QLatin1Char('/')))
            continue;
        updated.insert(pin);
    }
    m_pinnedNotes = updated;
}
