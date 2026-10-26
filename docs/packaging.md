# Packaging

Notes for turning a build into something that can be installed. Nothing here
is automated yet; these are the steps and the traps.

Qt is used under the LGPL and must be **linked dynamically**. A static Qt
build would change the licensing obligations, so the build refuses one.

## What has to ship

| | |
| --- | --- |
| `lyrics-wallpaper` | the application |
| `themes/*.json` | themes the user can add to. The default is also compiled into the binary, so the application draws something even if these are missing |
| Qt libraries and plugins | see each platform below |
| the KDE plugin | Linux only, and installed separately; see [kde-plugin.md](kde-plugin.md) |

`cmake --install` puts the first three in place. The Qt runtime is the part
each platform does differently.

```sh
cmake --preset release
cmake --build --preset release
cmake --install build/release --prefix /where/it/goes
```

The debug tools (`lyrics-monitor`, `view-preview`, `media-monitor`,
`desktop-probe`) are not installed. Build with `-DLW_BUILD_TOOLS=OFF` to leave
them out entirely.

## Windows

### Collecting Qt

`windeployqt` copies the Qt libraries and plugins next to the binary. It needs
to be told about the QML, because the QML this application loads is inside the
executable's resources and the scanner cannot see it there:

```bat
cd build\release\bin
windeployqt --release --qmldir ..\..\..\src lyrics-wallpaper.exe
```

Check afterwards that these arrived, because a missing one fails at runtime
rather than at build time:

- `sqldrivers\qsqlite.dll` — without it the lyrics cache silently does
  nothing and every song is fetched again on every play
- `tls\` — without it every HTTPS request fails and no lyrics are ever found
- `platforms\qwindows.dll`
- the Qt Quick and Qt Quick Controls QML modules

### The installer

Nothing is built yet. When it is, two things matter beyond copying files:

**An application identity.** A toast notification with buttons needs an
AUMID and a Start Menu shortcut carrying it. Until then notifications come
through the tray icon and carry no buttons, which is why "don't notify for
this artist" lives in the settings rather than on the notification.

**Starting with the session** is handled by the application itself, through
the per-user `Run` registry key, and asked about on the first run. An
installer must not add its own entry: there would then be two, and turning it
off in the settings would not turn it off.

### Uninstalling

The application writes to three places, all per-user:

- settings: `%LOCALAPPDATA%\lyrics-wallpaper\lyrics-wallpaper\settings.json`
- cache and log: `%APPDATA%\lyrics-wallpaper\lyrics-wallpaper\`
- the login entry, if the user turned it on

## Linux

### Distribution packages

Qt comes from the distribution, so there is nothing to collect. The runtime
dependencies are:

- Qt 6 Core, Gui, Quick, Qml, QuickControls2, Network, Sql, DBus, Widgets
- the Qt SQLite driver, which some distributions split into its own package
  (`qt6-qtbase-mysql`-style splits vary; the SQLite one is the one that
  matters)
- a desktop with MPRIS, which is every modern one

The install puts a `.desktop` file in `share/applications`, so the application
appears in the launcher.

The KDE wallpaper plugin is a separate concern with its own destinations and
its own instructions; see [kde-plugin.md](kde-plugin.md). A distribution
packaging both should keep them as separate packages, because the application
is useful without the plugin on desktops that are not KDE.

### AppImage and Flatpak

Neither is set up. Two things to know before trying:

**The KDE plugin cannot work from a sandbox.** It has to be loaded by the
Plasma shell, which is outside the sandbox and will not see a QML module
inside one. A Flatpak of the application would need the plugin installed on
the host separately, which rather defeats the point.

**The local socket has to cross the sandbox.** The application serves the
lyrics state on a socket the plugin connects to. Inside a sandbox that socket
is not where the plugin looks.

An AppImage of the application alone, for non-KDE desktops, has neither
problem.

### Uninstalling

Per-user state, left behind by any package manager:

- settings: `~/.config/lyrics-wallpaper/lyrics-wallpaper/settings.json`
- cache and log: `~/.local/share/lyrics-wallpaper/lyrics-wallpaper/`
- the autostart entry: `~/.config/autostart/lyrics-wallpaper.desktop`
- the plugin's own settings, inside Plasma's desktop configuration

## Things that will break a package

**The SQLite driver.** It is a plugin, so it is missing rather than
unresolved: nothing fails to start, the cache simply never works. Every song
is then fetched from the network on every play.

**TLS.** Same shape of problem. Without it every lyrics lookup fails and the
application looks as though no song has lyrics.

**The QML.** It is in the executable's resources, so `windeployqt` cannot find
it by scanning and must be pointed at the source tree. Forgetting this
produces an application that starts, sits in the tray, and draws nothing.

All three fail at runtime and none of them fails loudly. Run the packaged
build and play one song with lyrics before calling it done.
