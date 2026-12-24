# Architecture

Omapad splits logic cleanly between C++ (`omapad_core` static library) and declarative Qt Quick QML views.

## Layer Overview

```text
QML Views (Main.qml, Sidebar.qml, EditorTabBar.qml, dialogs)
   |
   |  Q_PROPERTY bindings / Q_INVOKABLE calls / Qt signals
   v
C++ Core (omapad_core)
   ├── Backend            # Active document, undo/save/recovery, live colors.toml watcher,
   │                      # Markdown-to-HTML rendered preview with Omarchy CSS
   ├── FolderBrowser      # Multi-root workspace folders, QFileSystemWatcher, date buckets,
   │                      # pins, full-text search snippets, wikilinks, persisted buffer tabs
   ├── MarkdownHighlighter# Live inline styling (bold/italic/strike/code/wikilinks/highlights/callouts)
   ├── SystemTheme        # xdg-desktop-portal dark/light + text scale + Hyprland rounding socket
   ├── PortalFilePicker   # Async D-Bus xdg-desktop-portal open/save/folder dialogs
   └── Translator         # Live Omarchy language & RTL layout direction
```

## Key Design Decisions

### 1. Lightweight Buffer Tabs on a Proven Single Document
Instead of duplicating `QTextDocument`, highlighter, and recovery lock state per tab, `FolderBrowser` stores lightweight tab metadata (`path`, `title`, `cursorPos`, `scrollY`) in `QSettings`.
Switching tabs saves the current tab's cursor and scroll position, guards unsaved edits through `Backend`'s existing dialog/save flow, loads the target note, and restores its position.

### 2. Dual-Mode Sidebar Without Clutter
- When **1 workspace folder** is configured, `FolderBrowser::rebuildNoteList()` emits a pure Scratchpad-style list grouped by `Pinned`, `Today`, `Yesterday`, `Previous 7 Days`, `Previous 30 Days`, and `Older`.
- When **2 or more folders** are added, it switches to collapsible folder sections showing per-folder note counts while keeping cross-folder live search across all roots.

### 3. Zero-WebEngine Rendered Preview
`Backend::renderedMarkdownHtml()` preprocesses task checkboxes (`- [ ]` / `- [x]`), callout tags (`> [!NOTE]`), and `[[wikilinks]]` (`omapad-wiki:` URLs), passes the result through `QTextDocument::setMarkdown(..., MarkdownDialectGitHub)`, and injects live Omarchy theme CSS.
The resulting HTML renders inside a read-only selectable `TextEdit` with zero Chromium overhead.

### 4. Event-Driven Desktop Integration
- Theme changes trigger `QFileSystemWatcher` on `~/.local/state/omarchy/current/theme/colors.toml` (debounced 100ms, re-armed after theme switches).
- Window rounding follows Hyprland's `decoration:rounding` via `.socket2.sock` `configreloaded` events without polling.
- Launcher icon updates rewrite `~/.local/share/icons/hicolor/scalable/apps/omapad.svg` using atomic `QSaveFile`.
