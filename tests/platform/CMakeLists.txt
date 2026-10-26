# The player selection rules contain no platform calls, so they are tested
# everywhere.
lw_add_test(tst_player_selector
    SOURCES tst_player_selector.cpp
    LIBS lw::core lw::platform
)

# Only the backend that CMake compiled has a source to exercise.
if(WIN32)
    lw_add_test(tst_windows_media_source
        SOURCES tst_windows_media_source.cpp
        LIBS lw::core lw::platform
    )
endif()
