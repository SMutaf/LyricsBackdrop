# The KDE Plasma wallpaper plugin

On Windows the application owns a window and moves it onto the desktop,
underneath the icons. It cannot do that on KDE: the desktop belongs to the
Plasma shell, and the only way into it is a wallpaper plugin that the shell
loads and draws itself.

So on KDE the lyrics are a wallpaper you choose, the same way you choose a
picture. The application still does all the work — finding what is playing,
fetching the lyrics, deciding which line is current — and sends the result to
the plugin over a local socket.

The lyrics themselves are drawn by the same QML file the window on Windows
uses. Only the wallpaper underneath and the "not running" message are written
separately here.

## What gets installed

Two things, in two places:

| What | Where | Why |
| --- | --- | --- |
| `libyricswallpaperqml.so` and its `qmldir` | `<qml dir>/com/github/smutaf/lyricswallpaper/` | The shell loads this to reach the application over the socket. It also carries the shared lyrics view. |
| The wallpaper package | `<data dir>/plasma/wallpapers/com.github.smutaf.lyricswallpaper/` | What Plasma lists in its wallpaper settings. |

Both are installed by `cmake --install`. The destinations can be moved:

```sh
cmake --preset release \
    -DLW_QML_INSTALL_DIR=lib/qt6/qml \
    -DLW_PLASMA_WALLPAPER_DIR=share/plasma/wallpapers
cmake --build --preset release
sudo cmake --install build/release
```

To install for one user instead, without root:

```sh
cmake --preset release -DCMAKE_INSTALL_PREFIX="$HOME/.local"
cmake --build --preset release
cmake --install build/release
```

A per-user install needs Plasma to be told where to look for the QML module,
because `~/.local/lib/qt6/qml` is not searched by default:

```sh
export QML_IMPORT_PATH="$HOME/.local/lib/qt6/qml:$QML_IMPORT_PATH"
```

Put that in `~/.config/plasma-workspace/env/lyrics-wallpaper.sh` so it applies
to the shell itself, then log out and back in.

## Choosing it

1. Start `lyrics-wallpaper` and leave it running. Nothing appears yet.
2. Right-click the desktop and choose **Configure Desktop and Wallpaper**.
3. Set **Wallpaper type** to **Lyrics**.
4. Apply.

Plasma has to be restarted after installing the plugin for the first time, or
it will not list it:

```sh
systemctl --user restart plasma-plasmashell
```

## Keeping your wallpaper

The plugin becomes your wallpaper, so whatever was there stops being drawn.
The application reads your current wallpaper **before** you switch and writes
it into the plugin's settings, and the plugin draws it underneath the lyrics.
Your desktop keeps looking like your desktop.

If you switched before the application had run, or you want a different
picture behind the lyrics, set it on the plugin's own settings page:
**Configure Desktop and Wallpaper → Lyrics**.

That page covers only the picture underneath. How the lyrics look — font,
colours, position, how the lines move — is the style document, and belongs to
the application, so that a look you choose applies whether the lyrics are on a
desktop or in a window. The document travels down the same socket as the
lyrics, so an edit shows here without the plugin being touched.

## When nothing appears

The plugin says *Waiting for lyrics-wallpaper to start* whenever it is not
connected, so an empty desktop is explained rather than merely empty. If it
keeps saying that:

- Check the application is running.
- Check they agree on the socket. The application serves on
  `lyrics-wallpaper-state` unless told otherwise; the plugin's settings page
  has the same name in **Connect to**.
- Look for a protocol complaint in the shell's log. The plugin is installed
  once and the application is updated separately, so the two can end up
  speaking different versions:

  ```sh
  journalctl --user -u plasma-plasmashell -f | grep lw.kde
  ```

  Reinstalling the plugin from the same source as the application fixes it.

## Known gaps

**Animations do not stop when a window covers the desktop.** On Windows the
application is told when something goes full screen and the view stops
animating entirely. A normal application on Wayland is not told what other
windows are doing, by design, so this needs a route of its own through the
compositor. Until then the view keeps animating when it might not need to,
which costs battery but is never wrong on screen. The state stream already
carries the flag, so only the detection is missing.

**One screen.** The plugin draws on whichever screens Plasma gives it, but the
application reports the primary screen's geometry only.
