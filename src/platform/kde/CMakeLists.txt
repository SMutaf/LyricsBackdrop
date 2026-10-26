# The KDE Plasma wallpaper plugin.
#
# It is two things installed in two places. The QML module below is a library
# the Plasma shell loads, which holds the socket connection and the shared
# view; the package beside it is what Plasma lists in its wallpaper settings
# and is nothing but QML and metadata.
#
# The lyrics themselves are not here. They are the same shared view the window
# on Windows uses, reached out of the resources this library carries, which is
# what keeps the two from drifting apart.

qt_add_library(lyricswallpaperqml SHARED)

qt_add_qml_module(lyricswallpaperqml
    URI com.github.smutaf.lyricswallpaper
    VERSION 1.0
    SOURCES
        lyrics_stream.h
        lyrics_stream.cpp
)

target_include_directories(lyricswallpaperqml PRIVATE "${PROJECT_SOURCE_DIR}/src")

target_link_libraries(lyricswallpaperqml
    PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        lw::core
        lw::state
        lw::view
        lw::warnings
        lw::sanitizers
)

# Where Plasma looks for QML modules, and where it looks for wallpapers.
# Overridable so a distribution can put them wherever it keeps such things.
set(LW_QML_INSTALL_DIR "lib/qt6/qml" CACHE STRING "Where QML modules are installed")
set(LW_PLASMA_WALLPAPER_DIR "share/plasma/wallpapers"
    CACHE STRING "Where Plasma wallpaper packages are installed")

install(TARGETS lyricswallpaperqml
    LIBRARY DESTINATION "${LW_QML_INSTALL_DIR}/com/github/smutaf/lyricswallpaper")

install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/qmldir"
        "${CMAKE_CURRENT_BINARY_DIR}/lyricswallpaperqml.qmltypes"
    DESTINATION "${LW_QML_INSTALL_DIR}/com/github/smutaf/lyricswallpaper"
    OPTIONAL)

install(DIRECTORY package/
    DESTINATION "${LW_PLASMA_WALLPAPER_DIR}/com.github.smutaf.lyricswallpaper")
