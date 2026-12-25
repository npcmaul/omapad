<div align="center">
  <img src="pkgbuild/omapad.svg" alt="Omapad logo" width="88" height="88" />
  <h1>Omapad</h1>
  <p><strong>A fast, native Qt 6 Markdown notes app for Omarchy Linux.</strong></p>
  <p>
    <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="MIT License" /></a>
    <img src="https://img.shields.io/badge/Qt-6%20%2F%20QML-41CD52.svg" alt="Qt 6 / QML" />
    <img src="https://img.shields.io/badge/platform-Omarchy%20%2F%20Arch%20Linux-1793D1.svg" alt="Omarchy / Arch Linux" />
    <img src="https://img.shields.io/badge/tests-138%2F138%20passing-brightgreen.svg" alt="Tests Passing" />
  </p>
  <p>
    <a href="#screenshots">Screenshots</a> ·
    <a href="#features">Features</a> ·
    <a href="#quickstart">Quickstart</a> ·
    <a href="#usage--shortcuts">Shortcuts</a> ·
    <a href="#architecture">Architecture</a> ·
    <a href="#credits--license">Credits</a>
  </p>
</div>

---

## Why Omapad?

**Omapad** is a lightweight (~1.4 MB native binary) Markdown writing app built with C++17, Qt 6, and Qt Quick.
It combines the distraction-free reliability of [`omacom/omawrite`](https://github.com/omacom/omawrite) with the clean layout and daily note-taking workflow of [`waterrmalann/scratchpad`](https://github.com/waterrmalann/scratchpad), designed natively for [Omarchy](https://omarchy.org/) Linux.

No Electron, no Chromium, no account, and no proprietary database.
Every note is a plain `.md` file inside folders you own.

### Scope Boundaries

- **Inside scope:** Fast local Markdown editing, multi-root folder workspaces, lightweight buffer tabs, themed rendered Markdown preview, wikilinks, auto-save, crash recovery, and live Omarchy theme/rounding/language sync.
- **Outside scope:** Cloud sync servers, plugin marketplaces, proprietary note databases, or embedded WebEngine/Chromium browsers.

---

## Screenshots

### 1. Multi-Root Collapsible Folders, Buffer Tabs & Live Edit Mode
<p align="center">
  <img src="docs/screenshots/01-multi-folder-edit.png" alt="Omapad showing two collapsible workspace folders, buffer tabs, and live Markdown edit mode" width="900" />
</p>

*Combine multiple unrelated folders (`Product Docs`, `Daily Notes`) as collapsible sections in the sidebar. Open notes appear as buffer tabs across the top (`Architecture`, `Standup`, `Getting Started with Omapad`) with a one-click `Preview` pill toggle.*

### 2. Rendered GitHub-Flavored Markdown Preview (`Ctrl+Shift+M`)
<p align="center">
  <img src="docs/screenshots/02-rendered-preview.png" alt="Omapad rendered Markdown preview with headings, checkboxes, callout, bordered GFM table, and code block" width="900" />
</p>

*Obsidian-style rendered preview powered by Qt 6's `MarkdownDialectGitHub` with live Omarchy CSS - scaled headings, `☑`/`☐` task checkboxes, clickable `[[wikilinks]]`, callout labels, bordered GFM tables, and styled code blocks (zero WebEngine/Chromium bloat).*

### 3. Cross-Folder Live Search (`Ctrl+Shift+F`)
<p align="center">
  <img src="docs/screenshots/03-cross-folder-search.png" alt="Omapad cross-folder sidebar search showing matched note snippet" width="900" />
</p>

*Search note titles and contents across all workspace folders simultaneously with matched line snippets.*

### 4. Distraction-Free Focus Mode (`Ctrl+\`)
<p align="center">
  <img src="docs/screenshots/04-focus-collapsed.png" alt="Omapad with sidebar collapsed for full-width distraction-free reading and writing" width="900" />
</p>

*Collapse the sidebar for a full-width canvas; click the top-left `≡` button or press `Ctrl+\` anytime to bring it back.*

### 5. Live Omarchy Theme Sync (Zero Restart)
<p align="center">
  <img src="docs/screenshots/05-theme-catppuccin-latte.png" alt="Omapad automatically styled with Omarchy Catppuccin Latte light theme" width="445" />
  <img src="docs/screenshots/06-theme-tokyo-night.png" alt="Omapad automatically styled with Omarchy Tokyo Night dark theme" width="445" />
</p>

*Switch your Omarchy desktop theme and Omapad re-renders its entire UI, rendered Markdown preview CSS, syntax highlighting, corner rounding, and launcher icon palette live without restarting.*

| What Updates Live | Source | Mechanism |
| --- | --- | --- |
| Color palette & dark/light mode | `~/.local/state/omarchy/current/theme/colors.toml` | `QFileSystemWatcher` (debounced 100ms, re-armed after switch) |
| Rendered Markdown preview CSS | Active `Backend` theme properties | Re-generates themed HTML automatically on theme change |
| Window & dialog corner rounding | Hyprland `decoration:rounding` | Event-driven `.socket2.sock` `configreloaded` listener |
| Desktop text scale | `org.gnome.desktop.interface` `text-scaling-factor` | `xdg-desktop-portal` Settings signal |
| Launcher icon palette | `~/.local/share/icons/hicolor/scalable/apps/omapad.svg` | Atomic `QSaveFile` regeneration on theme change |

---

## Features

- **Scratchpad-inspired layout:** Clean top `File | Edit | View` menu bar, collapsible & manually resizable sidebar (`150px`-`560px` drag edge with accent hover grip, always docked side-by-side with zero overlap on portrait/narrow windows), and bottom status bar (`Ln, Col`, word count, zoom `%`, line endings, encoding).
- **Multi-root folder workspaces:** Combine multiple unrelated folders via `File -> Add Folder to Workspace...`.
  - With **1 folder**, the sidebar displays a pure date-grouped list (`Pinned`, `Today`, `Yesterday`, `Previous 7 Days`, `Previous 30 Days`, `Older`).
  - With **2+ folders**, each folder appears as a clean collapsible section header with note counts and cross-folder live search.
  - Right-click any folder header to create a note there, open it in your file manager, or remove it from the workspace without deleting files on disk.
- **Lightweight buffer tabs:** Click notes to open or switch tabs across the top of the editor.
  - Remembers open tabs, cursor position, and scroll offset across restarts.
  - Press `Ctrl+W` or middle-click a tab to close it and jump to its neighbor.
- **Rendered Markdown preview (`Ctrl+Shift+M`):** Switch instantly between editable mode and an Omarchy-themed GitHub-flavored Markdown view (`QTextDocument::MarkdownDialectGitHub`).
  - Renders scaled H1-H6 headings, bold/italic/strikethrough, inline code, fenced code blocks, blockquotes with an accent left bar, bordered GFM tables, horizontal rules, task checkboxes (`☐` / `☑`), callout labels (`[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]`, `[!CAUTION]`), and clickable `[[wikilinks]]` and URLs.
- **Live Omarchy desktop integration:** Watches `~/.local/state/omarchy/current/theme/colors.toml`, desktop `text-scaling-factor`, `~/.config/omarchy/language` (with RTL mirroring), and Hyprland's `decoration:rounding` via its event socket with zero polling.
  - Updates the user-local desktop icon palette in `~/.local/share/icons/hicolor/scalable/apps/omapad.svg` live whenever Omarchy switches theme.
- **Data safety inherited from Omawrite:** Atomic saves (`QSaveFile`), auto-save for saved documents, crash-recovery snapshots, external-change detection and reload prompts, background word counting, and accent-insensitive find & replace.

---

## Quickstart

### Requirements

- Arch Linux / Omarchy (or Linux with Qt 6)
- `qt6-base`, `qt6-declarative`, `qt6-wayland`
- `cmake`, `make`, and a C++17 compiler
- `xdg-desktop-portal` with a desktop portal backend (for native open/save/folder dialogs)

### Build, Test, and Install

```sh
git clone https://github.com/npcmaul/omapad.git
cd omapad
./bin/test
cmake --install build --prefix ~/.local
```

After installing, launch **Omapad** from your application launcher (`Super + Space` on Omarchy) or from the terminal:

```sh
omapad                 # Reopens last note and workspace (defaults to ~/Documents/Scratchpad)
omapad ~/Notes         # Opens a folder as the workspace
omapad path/to/doc.md  # Opens a specific Markdown file
omapad --help          # Shows CLI usage without opening a window
```

To uninstall the user-local copy:

```sh
xargs rm < build/install_manifest.txt
```

---

## Usage & Shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+\` | Toggle sidebar (stays side-by-side on narrow/portrait windows with zero overlap) |
| `Ctrl+Shift+N` | Create an instant new note (no blocking dialog) |
| `Ctrl+Shift+F` | Focus sidebar search across all workspace folders |
| `Ctrl+Shift+M` | Toggle rendered Markdown preview / edit mode |
| `Ctrl+W` | Close active buffer tab |
| `Ctrl+S` / `Ctrl+Shift+S` | Save / Save As |
| `Ctrl+O` | Open single file |
| `Ctrl+N` | Open new window |
| `Ctrl+P` | Print / export PDF |
| `Ctrl+F` / `Ctrl+H` | Find / Find & Replace |
| `Ctrl+Z` / `Ctrl+Shift+Z` / `Ctrl+Y` | Undo / Redo |
| `Ctrl+B` / `Ctrl+I` / `Ctrl+Shift+X` / `Ctrl+K` | Bold / Italic / Strikethrough / Insert link |
| `Ctrl+Click` | Open URL in browser or open/create `[[wikilink]]` note |
| `Ctrl+=` / `Ctrl+-` / `Ctrl+0` | Zoom in / Zoom out / Reset zoom (or `Ctrl+scroll`) |
| `F11` / `Super+F` | Toggle fullscreen |
| `F1` / `Ctrl+/` | Open keyboard shortcuts reference |

### Context Menus

- **Right-click a note in the sidebar:** Pin / Unpin, Rename, Show in folder, Delete (moves safely to trash).
- **Right-click a folder header (multi-root mode):** New Note Here, Show in folder, Remove from Workspace (files stay on disk).

---

## Architecture

```text
omapad/
├── CMakeLists.txt              # Builds omapad_core, omapad, omapad_tests, and install rules
├── bin/
│   ├── build                   # CMake Release build helper
│   └── test                    # Runs ctest offscreen
├── .github/workflows/test.yml  # Arch Linux CI build and test pipeline
├── docs/screenshots/           # README screenshots
├── fonts/                      # Bundled IBM Plex Mono (SIL OFL 1.1)
├── pkgbuild/
│   ├── omapad.desktop          # Launcher desktop entry
│   └── omapad.svg              # Base scalable vector icon
├── src/
│   ├── main.cpp                # App bootstrap and QML context wiring
│   ├── backend.{h,cpp}         # Document state, auto-save, theme watcher, Markdown HTML renderer
│   ├── folderbrowser.{h,cpp}   # Multi-root folders, date buckets, pins, search, wikilinks, tabs
│   ├── markdownhighlighter.*   # Live inline markup, callouts, wikilinks, highlights, search
│   ├── systemtheme.{h,cpp}     # Portal dark mode, text scale, live Hyprland rounding socket
│   ├── portalfilepicker.*      # Native xdg-desktop-portal file and folder chooser
│   ├── translator.{h,cpp}      # Live Omarchy language & RTL mirroring
│   ├── cli.{h,cpp}             # Headless CLI usage handler
│   ├── Main.qml                # Window layout, menu bar, preview pane, editor, status bar
│   ├── Sidebar.qml             # Scratchpad-style collapsible sidebar and search
│   ├── EditorTabBar.qml        # Buffer tab bar and Preview/Edit toggle
│   ├── NameDialog.qml          # Rename / create dialog
│   ├── MoveDialog.qml          # Folder move picker dialog
│   └── i18n/                   # 50 language catalogs keyed by English text
└── tests/
    └── omapad_tests.cpp        # Unit, catalog, FolderBrowser, and real-window UI click tests
```

See [ARCHITECTURE.md](ARCHITECTURE.md) for component responsibilities and data flow, and [CONTRIBUTING.md](CONTRIBUTING.md) if you want to help improve Omapad.

---

## Empirical Validation

Verified locally on Omarchy Linux (`Qt 6.12.1`, Release build, zero compiler warnings, zero QML runtime warnings):

| Check | Command | Result |
| --- | --- | --- |
| Full Qt test suite (unit, catalog, real-window UI clicks, multi-root workspace, tabs, rendered preview) | `./bin/test` | **PASS** (`138/138` passed in `42.32s`) |
| CLI help check | `./build/omapad --help` | **PASS** |
| Local desktop install | `cmake --install build --prefix ~/.local` | **PASS** (`1.4M` binary) |
| Live screenshot verification | Synthetic `1240x820` captures | **PASS** (`6` feature & theme screenshots in `docs/screenshots/`) |

---

## Reading Order

1. [README.md](README.md) - Overview, shortcuts, and quickstart.
2. [ARCHITECTURE.md](ARCHITECTURE.md) - How C++ backends and QML views cooperate.
3. [CHANGELOG.md](CHANGELOG.md) - Release history.
4. [CONTRIBUTING.md](CONTRIBUTING.md) - Development setup and pull request guidelines.

---

## Credits & License

Omapad is released under the **MIT License**. See [LICENSE](LICENSE) for full terms.

- **Upstream codebase & safety engineering:** Forked from **[omacom/omawrite](https://github.com/omacom/omawrite)** (MIT License) - core Qt 6 editor, `QTextDocument` round-trip handling, auto-save, crash recovery, portal file chooser, Omarchy theme/language sync, and bundled IBM Plex Mono font (SIL OFL 1.1, copyright IBM Corp.).
- **UX & layout inspiration:** Designed after **[waterrmalann/scratchpad](https://github.com/waterrmalann/scratchpad)** (MIT License) - clean menu bar, `[≡ Search]` + `[+ New Note]` date-grouped sidebar, pinned notes, wikilink navigation, and Notepad-style status bar.
- **Desktop ecosystem:** Built for **[Omarchy](https://omarchy.org/)**.

---

## Disclaimer

- Omapad is an **independent, community-maintained project** and is **not** affiliated with, endorsed by, or officially supported by Omacom / Omarchy or the author of `waterrmalann/scratchpad`.
- This software is provided **"as is"**, without warranty of any kind, express or implied, under the terms of the [MIT License](LICENSE).
- Although Omapad inherits atomic saves and recovery snapshots from Omawrite, always keep backups or Git version control for critical notes.
