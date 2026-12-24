# Contributing to Omapad

Thank you for checking out Omapad.
Bug reports, documentation improvements, and focused pull requests are welcome.

## Development Setup

On Arch Linux / Omarchy:

```sh
sudo pacman -S --needed base-devel cmake qt6-base qt6-declarative qt6-wayland ttf-ibm-plex xdg-desktop-portal
```

Build and run the full offscreen test suite:

```sh
./bin/test
```

Lint QML changes before committing:

```sh
/usr/lib/qt6/bin/qmllint --unqualified disable src/*.qml
```

## Guidelines

- Keep `src/` flat so `CMakeLists.txt` picks up new files automatically.
- Do not add polling timers for desktop state; use Qt watchers, D-Bus signals, or sockets.
- Keep `src/i18n/en.json` in sync whenever you add or change visible `qsTr()` / `tr()` strings (checked automatically by `omapad_tests`).
- Never suppress compiler warnings or QML warnings.
- Run `./bin/test` and make sure all tests pass before opening a pull request.

## Upstream Note

Omapad inherits its core editor safety mechanisms from [omacom/omawrite](https://github.com/omacom/omawrite).
Please keep credits and MIT license notices intact.
