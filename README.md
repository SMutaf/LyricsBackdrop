# lyrics-wallpaper

Time-synced song lyrics rendered on your own desktop wallpaper, behind the
desktop icons.

When a track starts playing in any media player, lyrics-wallpaper detects it,
fetches time-synced lyrics and scrolls them across the desktop background in
time with the music. The application runs quietly in the system tray and is
designed to do almost nothing while no lyric line is changing.

> Status: early development. Media detection works on Windows and Linux and
> can be watched with the `media-monitor` tool, and the timing engine behind
> the scrolling is in place. Nothing fetches lyrics yet and there is no user
> interface. See [Roadmap](#roadmap).

## Platforms

| Platform | Media detection | Wallpaper rendering |
| --- | --- | --- |
| Windows 10/11 | Global System Media Transport Controls | Window attached behind the desktop icons |
| Linux (KDE Plasma) | MPRIS over D-Bus | Plasma wallpaper plugin |

macOS is out of scope for now, but the architecture keeps it possible.

## Requirements

- A C++20 compiler
  - Windows: MSVC 2022 (Visual Studio 2022, "Desktop development with C++")
  - Linux: GCC 12+ or Clang 15+
- CMake 3.22 or newer
- Ninja
- Qt 6.5 or newer, with the modules `Core`, `Gui`, `Quick`, `Network`, `Sql`
  and `Test`, plus `DBus` on Linux

## Building

The project ships CMake presets, so the usual three commands are enough.

### Linux

Install the dependencies (Debian/Ubuntu example):

```sh
sudo apt install build-essential cmake ninja-build \
    qt6-base-dev qt6-declarative-dev libgl1-mesa-dev
```

Then build and test:

```sh
cmake --preset release
cmake --build --preset release
ctest --preset release
```

### Windows

Install Qt 6 with the Qt Online Installer (MSVC 2022 64-bit) and open a
"x64 Native Tools Command Prompt for VS 2022". Point CMake at the Qt
installation, for example:

```bat
set CMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --preset release
cmake --build --preset release
ctest --preset release
```

The build adds Qt's `bin` directory to the test environment automatically, so
`ctest` works without copying any DLLs.

The built executable is written to `build/<preset>/bin`.

### Build options

| Option | Default | Meaning |
| --- | --- | --- |
| `LW_WARNINGS_AS_ERRORS` | `ON` | `-Wall -Wextra -Wpedantic -Werror`, `/W4 /WX` on MSVC |
| `LW_ENABLE_SANITIZERS` | `OFF` | AddressSanitizer and UndefinedBehaviorSanitizer (GCC/Clang) |
| `LW_BUILD_TESTS` | `ON` | Build the Qt Test suite |
| `LW_BUILD_TOOLS` | `ON` | Build the developer debug tools in `tools/` |

Available presets: `debug`, `release` and `debug-asan` (Linux only, a Debug
build with both sanitizers enabled).

## Repository layout

```
cmake/          Shared CMake modules (warnings, sanitizers, module helper)
src/core        Models, interfaces, LRC parser, clock, sync engine, offsets
src/lyrics      Title normalizer, provider chain, LRCLIB client, SQLite cache
src/classifier  Music vs. non-music classification, MusicBrainz client
src/notifications  Notification service and sinks
src/state       Lyrics state stream contract and transports
src/platform    Windows, Linux and KDE specific backends
src/view        QML lyrics view and themes
src/app         Composition root, tray icon, settings
tests/          Qt Test suite, mirroring src/
tools/          Developer debug tools, not part of the application
themes/         Theme definitions as JSON data
docs/           Architecture and packaging notes
```

`core` and `lyrics` never include platform headers; CMake selects exactly one
platform backend per build.

## Debug tools

`media-monitor` prints every event the platform media source reports, so the
detection side can be checked without any user interface:

```sh
build/debug/bin/media-monitor          # Linux
build\debugin\media-monitor.exe      # Windows
```

Start it, play something in Spotify or a browser, and watch the track, state
and position events arrive. Press Ctrl+C to quit.

| Option | Meaning |
| --- | --- |
| `-p`, `--player <name>` | Follow one player only. On Linux this is an MPRIS bus name such as `org.mpris.MediaPlayer2.spotify`; Windows chooses the session itself and ignores it. |
| `-q`, `--quiet` | Hide the backend's own diagnostics, such as which players were discovered and which one is being followed. |

Pass `-DLW_BUILD_TOOLS=OFF` to leave the tools out of a build.

## Code style

The project uses `.clang-format` and `.clang-tidy` from the repository root.

```sh
clang-format -i $(git ls-files '*.cpp' '*.h')
clang-tidy -p build/debug $(git ls-files '*.cpp')
```

`clang-tidy` needs `compile_commands.json`, which CMake writes into the build
directory automatically.

## Roadmap

1. **Project scaffolding** â€” build system, layout, CI *(done)*
2. **Core contracts** — models, interfaces, clock *(done)*
3. **Windows media source** — system media session detection *(done)*
4. **Linux media source** — MPRIS over D-Bus with player selection *(done)*
5. **Core engine** — LRC parser, playback clock, sync engine *(done)*
6. Lyrics provider: normalizer, LRCLIB, SQLite cache
7. Content classifier
8. Notification service
9. Lyrics state stream
10. QML view
11. Windows wallpaper host
12. KDE Plasma wallpaper plugin
13. App layer: tray, settings, first run
14. Manual search and version picker
15. Polish, documentation and packaging

## License

lyrics-wallpaper is released under the GNU GPL, version 3; see [LICENSE](LICENSE).

Qt is used under the LGPL v3 and is linked dynamically.
