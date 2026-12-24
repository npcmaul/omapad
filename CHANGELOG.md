# Changelog

All notable changes to Omapad are documented in this file.

## v0.1.0 - 2026-12-24

Initial public release of Omapad, forked from `omacom/omawrite` with a `waterrmalann/scratchpad`-inspired layout and live Omarchy integration.

### Added
- Scratchpad-style top `File | Edit | View` menu bar, collapsible sidebar (`[≡]` + `Search` + `+ New Note` + date-grouped notes), and bottom status bar (`Ln, Col`, word count, zoom `%`, line endings, encoding).
- Multi-root folder workspaces (`File -> Add Folder to Workspace...`) with collapsible folder headers, note counts, cross-folder live search, and non-destructive removal from workspace.
- Lightweight buffer tab bar (`EditorTabBar.qml`) with active accent underline, middle-click and `Ctrl+W` close, and persisted cursor/scroll state.
- Instant zero-dialog note creation (`Ctrl+Shift+N` or `+ New Note`).
- Rendered GitHub-flavored Markdown preview (`Ctrl+Shift+M` or `Preview`/`Edit` pill) styled with live Omarchy CSS for headings, code blocks, blockquotes, GFM tables, checkboxes, callouts, and clickable `[[wikilinks]]`.
- Live Hyprland window corner rounding sync via `.socket2.sock` `configreloaded` events.
- Theme-adaptive vector launcher icon regenerated automatically in `~/.local/share/icons/hicolor/scalable/apps/omapad.svg` on theme changes.
- Automated `FolderBrowser`, multi-root workspace, buffer tab, rendered preview, and real-window UI click tests (`138/138` passing).
- GitHub Actions Arch Linux CI workflow (`.github/workflows/test.yml`).

### Credits
- Upstream base: `omacom/omawrite` (MIT)
- UX & layout inspiration: `waterrmalann/scratchpad` (MIT)
