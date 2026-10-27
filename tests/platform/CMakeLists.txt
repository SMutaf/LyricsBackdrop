# The player selection rules contain no platform calls, so they are tested
# everywhere.
lw_add_test(tst_player_selector
    SOURCES tst_player_selector.cpp
    LIBS lw::core lw::platform
)

# Plasma's configuration is parsed the same way whatever the machine, so the
# reading is tested everywhere even though only KDE has such a file.
lw_add_test(tst_plasma_wallpaper_config
    SOURCES tst_plasma_wallpaper_config.cpp
    LIBS lw::core lw::platform
)

# What the shell keeps for itself is the same arithmetic on every machine,
# so it is tested everywhere even though only one platform measures it today.
lw_add_test(tst_safe_area
    SOURCES tst_safe_area.cpp
    LIBS lw::core lw::platform
)

# Both backends write a login entry; the test aims whichever one was
# compiled at a throwaway location rather than at the real one.
lw_add_test(tst_autostart
    SOURCES tst_autostart.cpp
    LIBS lw::core lw::platform
)

# Only the backend that CMake compiled has a source to exercise.
if(WIN32)
    lw_add_test(tst_windows_media_source
        SOURCES tst_windows_media_source.cpp
        LIBS lw::core lw::platform
    )

    # This one talks to the real shell. It changes nothing and shows nothing,
    # but it is the only way to find out that a new Windows build has
    # rearranged the desktop again.
    lw_add_test(tst_wallpaper_host
        SOURCES tst_wallpaper_host.cpp
        LIBS lw::core lw::platform
    )

    # The column arithmetic is tested on its own; the measuring itself asks
    # the real shell, so what is checked there is that the answer is usable.
    lw_add_test(tst_desktop_icon_area
        SOURCES tst_desktop_icon_area.cpp
        LIBS lw::core lw::platform
    )
endif()
