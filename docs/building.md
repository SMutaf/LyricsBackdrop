# Building LyricsBackdrop

What it takes to build the application, where things are in this repository, and
the tools that come with it.

## Platforms

| Platform | Media detection | Wallpaper rendering |
| --- | --- | --- |
| Windows 10/11 | Global System Media Transport Controls | Window attached behind the desktop icons |
| Linux (KDE Plasma) | MPRIS over D-Bus | Plasma wallpaper plugin |

Windows is what the application is made for, built and tried on. The Linux
side is written, but it is no longer built along with the rest, and the KDE
plugin has never been run. macOS is out of scope for now, but the architecture
keeps it possible.

## Requirements

- A C++20 compiler
  - Windows: MSVC 2022 (Visual Studio 2022, "Desktop development with C++")
  - Linux: GCC 12+ or Clang 15+
- CMake 3.22 or newer
- Ninja
- Qt 6.5 or newer, with the modules `Core`, `Gui`, `Quick`, `Network`, `Sql`
  and `Test`, plus `DBus` on Linux
- Qt Shader Tools, optionally. With it, parts of the scene are drawn by
  shaders of their own; without it they are drawn the plainer way, which is
  also what happens at run time on a machine whose renderer cannot run them.
  The build says which of the two it has.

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
src/audio       Listening to the music: the transform, levels, beat, tempo
src/lyrics      Title normalizer, the lyrics sources, SQLite cache
src/classifier  Music vs. non-music classification, MusicBrainz client
src/notifications  Notification service and sinks
src/state       Lyrics state stream contract and transports
src/platform    Windows, Linux and KDE specific backends
src/artwork     Album covers made large, by a small neural network run on the processor
src/style       The style document: schema, layers, reactions, string physics
src/view        QML lyrics view, the scene items it draws with, and their shaders
src/app         Composition root, tray icon, settings
tests/          Qt Test suite, mirroring src/
tools/          Developer debug tools, not part of the application
themes/         Presets, as saved style documents in JSON
packaging/      Files an installed copy needs, such as the launcher entry
docs/           Architecture, packaging and the KDE plugin
```

`core` and `lyrics` never include platform headers; CMake selects exactly one
platform backend per build.

## Installing

```sh
cmake --preset release
cmake --build --preset release
cmake --install build/release --prefix /where/it/goes
```

On Windows a script makes the one file people download out of a release build.
[packaging.md](packaging.md) has that, the steps for both platforms, and the
three things that fail quietly if they are left out of a package.

## Debug tools

Small programs for looking at one part of the application at a time. They are
built into `build/<preset>/bin` and all take `--help`. Pass
`-DLW_BUILD_TOOLS=OFF` to leave them out of a build.

### lyrics-monitor

Runs the whole pipeline and prints the current lyric line as it changes,
along with whether each track was judged to be music and anything the
notification service decided to say about it. Start it, play a song, and the
lines should appear in time with the music.

```sh
build/debug/bin/lyrics-monitor
```

| Option | Meaning |
| --- | --- |
| `-p`, `--player <name>` | Follow one player only: an MPRIS bus name on Linux, the id of its application on Windows, such as `Spotify.exe`. |
| `--cache <path>` | Cache database to use. Defaults to the application data directory; `:memory:` throws it away on exit. |
| `--no-cache` | Ask the service every time. |
| `--no-musicbrainz` | Do not consult MusicBrainz about tracks the rules cannot settle; they stay `Uncertain`. |
| `--publish <socket>` | Also serve the state on a local socket, the way a view in another process receives it. |
| `--verbose` | Also print the backends' diagnostics, including every request made. |

### view-preview

Shows the lyrics view in an ordinary window, which is where it is developed
before there is a wallpaper to draw on.

```sh
build/debug/bin/view-preview                      # a placeholder song on a loop
build/debug/bin/view-preview --socket             # follow a running lyrics-monitor --publish
```

| Option | Meaning |
| --- | --- |
| `--socket <name>` | Follow a running application, exactly as the wallpaper plugin does. Without it a placeholder song plays on a loop. |
| `--theme <name\|path>` | A theme name from the theme directories, or a path to a JSON file. |
| `--list-themes` | Print the themes that can be found and exit. |
| `--wallpaper <path>` | Image to draw underneath, standing in for the user's wallpaper. |
| `--state <playing\|paused\|stopped>` | Playback state for the placeholder song, for checking the paused and idle looks. |
| `--desktop` | Put the view on the actual desktop, behind the icons, instead of in a window. Closing it puts the desktop back. |
| `--screenshot <path>` | Save a picture of the window and exit. |

### audio-probe

Prints what this machine is playing, as the analysis hears it: the levels,
the beat, the tempo and a row of bars for the spectrum. This is how the
listening is checked against real music rather than a test signal.

```
build\debug\bin\audio-probe.exe
```

| Option | Meaning |
| --- | --- |
| `--bins <count>` | How many frequency bands to print, up to 128. |
| `--pretend` | Use the invented beat the editor's preview uses and listen to nothing. |
| `--seconds <n>` | Stop after this long. |

### desktop-probe

Windows only. Reports how the desktop is arranged and what the wallpaper host
can see, and changes nothing. This is the first thing to run when the lyrics
do not appear on the desktop.

```
build\debug\bin\desktop-probe.exe
```

| Option | Meaning |
| --- | --- |
| `--dump` | Print the shell's windows as they actually are. Send this if attaching does not work on your machine. |
| `--watch` | Keep running and report wallpaper changes, Explorer restarts and anything covering the screen as they happen. |
| `--verbose` | Also print the platform code's own diagnostics. |

### media-monitor

Prints only what the media source reports, without touching the network.

```sh
build/debug/bin/media-monitor
```

| Option | Meaning |
| --- | --- |
| `-p`, `--player <name>` | As above. |
| `-q`, `--quiet` | Hide the backend's own diagnostics, such as which players were discovered. |

## KDE

On KDE the lyrics are a wallpaper you choose rather than a window the
application places, because the desktop belongs to the Plasma shell. See
[kde-plugin.md](kde-plugin.md) for installing and selecting it, and
for what it cannot do yet.

### ink-preview

Draws any theme, lyric style, card or screen into pictures without showing a
window, over any wallpaper and with any words. The pictures in the README and
in [the gallery](gallery.md) were made with it.

```
build\release\bin\ink-preview.exe --screen smoke --words words.lrc --seconds 5 --every 4 --out frames
```

| Option | Meaning |
| --- | --- |
| `--theme <name>` | The theme to draw. |
| `--screen <name>` | One of the full screens instead. |
| `--set <layer.key=value>` | Change a setting, such as `lyrics.lyricStyle=swell` or `lyrics.cardStyle=gradient`. Can be given more than once. |
| `--list-settings` | Print every setting there is, with its range or its choices. |
| `--words <file>` | An `.lrc` file, with or without the time of every word. |
| `--title`, `--artist`, `--artwork` | What the song is called, who sings it and its cover. |
| `--wallpaper <file>` | The picture under it all. |

## Code style

The project uses `.clang-format` and `.clang-tidy` from the repository root.

```sh
clang-format -i $(git ls-files '*.cpp' '*.h')
clang-tidy -p build/debug $(git ls-files '*.cpp')
```

`clang-tidy` needs `compile_commands.json`, which CMake writes into the build
directory automatically.

## Roadmap

1. **Project scaffolding** — build system, layout, CI *(done)*
2. **Core contracts** — models, interfaces, clock *(done)*
3. **Windows media source** — system media session detection *(done)*
4. **Linux media source** — MPRIS over D-Bus with player selection *(done)*
5. **Core engine** — LRC parser, playback clock, sync engine *(done)*
6. **Lyrics provider** — title normalizer, LRCLIB, SQLite cache *(done)*
7. **Content classifier** — music detection, MusicBrainz check *(done)*
8. **Notification service** — status routing, tray, wallpaper and desktop notification sinks *(done)*
9. **Lyrics state stream** — view contract, in-process and socket transports *(done)*
10. **QML view** — scrolling lyrics, themes, readability layer *(done)*
11. **Windows wallpaper host** — the view on the desktop, behind the icons *(done)*
12. **KDE Plasma wallpaper plugin** — the view inside the desktop shell *(written, not yet run)*
13. **App layer** — tray icon, settings, first run, logging *(done)*
14. **Manual search and version picker** — *(done, then taken out: few would find it, and fewer need it)*
15. **Polish** — documentation, packaging notes, the Windows installer *(done)*
16. **Several lyrics sources at once** — parallel lookup, best answer wins *(done)*
17. **Visual style editor** — the look as a layered document, edited live
    1. Document, schema, migration, the view rendering it, the bounded lyrics box *(done)*
    2. Editor window: category panel, live preview, generated controls, undo *(done)*
    3. Categories and controls: position, text, colours, animation, layout *(done)*
    4. Presets and themes: preset cards, saving, import and export *(done)*
18. **Audio-reactive scene editor** — effects that move with the music
    1. Audio capture and analysis: levels, beat, tempo, frequency bands *(done)*
    2. Scene elements and reactions: properties that follow the music *(done)*
    3. The first reacting theme, drawn and gated on what is playing *(done)*
    4. Lyric styles: word timing, seven ways to show the words, cards to pick one *(done)*
    5. Spectrum: a row of bars above the taskbar, each measuring itself *(done)*
    6. Shaders, with the plainer drawing kept as the fallback *(done)*
    7. Ink: filaments carried by a curling flow, simulated on the card *(done)*
    8. An editor for building scenes by hand — later
