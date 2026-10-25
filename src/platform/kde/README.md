# KDE Plasma wallpaper plugin

This directory will hold the Plasma wallpaper plugin: a QML package that reuses
the shared view from `src/view` and receives lyrics state from the application
over the IPC transport in `src/state`.

The plugin is installed into the Plasma shell rather than compiled into the
application binary, so it has no CMake target yet. It arrives with roadmap
step 11.
