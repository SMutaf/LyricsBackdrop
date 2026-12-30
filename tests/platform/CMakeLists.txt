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

    # The figure is read from Windows, which is where people read it as well.
    lw_add_test(tst_give_back_memory
        SOURCES tst_give_back_memory.cpp
        LIBS lw::core lw::platform psapi
    )

    # The desktop being thrown away and made again, as it is each time the
    # wallpaper changes, with a window of its own standing in for it.
    lw_add_test(tst_desktop_rebuilt
        SOURCES tst_desktop_rebuilt.cpp
        LIBS lw::core lw::platform Qt6::GuiPrivate Qt6::Quick
    )

    # The same with everything shown larger, as Windows sets most laptops up:
    # a pixel is then not a pixel, and mistaking one for the other leaves the
    # view short of the edges of the screen.
    add_test(NAME tst_desktop_rebuilt_scaled COMMAND tst_desktop_rebuilt)
    set_tests_properties(tst_desktop_rebuilt_scaled PROPERTIES
        ENVIRONMENT "QT_SCALE_FACTOR=1.25"
    )
    if(LW_QT_BIN_DIR)
        set_tests_properties(tst_desktop_rebuilt_scaled PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${LW_QT_BIN_DIR}"
        )
    endif()
endif()
