# Packaging

Notes for turning a build into something that can be installed. On Windows a
script does it; elsewhere these are the steps and the traps.

Qt is used under the LGPL and must be **linked dynamically**. A static Qt
build would change the licensing obligations, so the build refuses one.

## What has to ship

| | |
| --- | --- |
| `lyricsbackdrop` | the application |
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

One command makes the one file people download, out of a release build:

```bat
powershell -ExecutionPolicy Bypass -File packaging\windows\make_installer.ps1
```

It needs [Inno Setup 7](https://jrsoftware.org/isinfo.php) and leaves two
things in `build\installer`: the application's folder, which can be run as it
is, and `LyricsBackdrop-Setup.exe`. The version is the one in the top
`CMakeLists.txt`, carried by the program itself.

### Collecting Qt

`windeployqt` copies the Qt libraries and plugins next to the binary. It needs
to be told about the QML, because the QML this application loads is inside the
executable's resources and the scanner cannot see it there. The script checks
afterwards that these arrived, because a missing one fails at runtime rather
than at build time:

- `sqldrivers\qsqlite.dll` — without it the lyrics cache silently does
  nothing and every song is fetched again on every play
- `tls\` — without it every HTTPS request fails and no lyrics are ever found
- `platforms\qwindows.dll`
- the Qt Quick and Qt Quick Controls QML modules

It does not bring Microsoft's C++ runtime, without which nothing starts on a
computer that has never had it. The script puts it beside the program, so that
no administrator is needed. Taken out again are the looks of Qt's controls
that are not used, the software OpenGL and the other databases, which
together weigh as much as the rest.

### The installer

`lyricsbackdrop.iss` installs for the user who runs it, in
`%LOCALAPPDATA%\Programs\LyricsBackdrop`, and asks for no administrator.

A running copy has to go before its files can be replaced, and closing its
window does not do that. The installer runs `lyricsbackdrop.exe --quit`, which
asks the copy that is running to quit and waits until it has.

`AppId` must never change: it is how a newer version finds the older one.

**An application identity.** A toast notification with buttons needs an
AUMID and a Start Menu shortcut carrying it. Until then notifications come
through the tray icon and carry no buttons, which is why "don't notify for
this artist" lives in the settings rather than on the notification.

**Starting with the session** is handled by the application itself, through
the per-user `Run` registry key, and asked about on the first run. The entry
says `--background`, which starts the application without its window; started
any other way, from the installer's last page too, it opens it. The
installer must not add its own entry: there would then be two, and turning it
off in the settings would not turn it off. It does take the application's away
when it is uninstalled.

### New versions

The application asks GitHub once a day for the latest release and says so when
its tag, as in `v1.2.0`, is newer than itself. So a new version is: the number
in `CMakeLists.txt`, the script, and a release under that tag with
`LyricsBackdrop-Setup.exe` in it, always by that name. The address
`releases/latest/download/LyricsBackdrop-Setup.exe` then stays the same.
Running the new file over the old version keeps every setting.

### Uninstalling

The application writes to three places, all per-user. The uninstaller removes
the last, and asks about the other two:

- settings: `%LOCALAPPDATA%\LyricsBackdrop\settings.json`
- cache and log: `%APPDATA%\LyricsBackdrop\`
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

- settings: `~/.config/LyricsBackdrop/settings.json`
- cache and log: `~/.local/share/LyricsBackdrop/`
- the autostart entry: `~/.config/autostart/lyricsbackdrop.desktop`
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
