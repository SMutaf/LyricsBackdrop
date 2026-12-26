lw_add_test(tst_models
    SOURCES tst_models.cpp
    LIBS lw::core
)

lw_add_test(tst_clock
    SOURCES tst_clock.cpp
    LIBS lw::core
)

lw_add_test(tst_interfaces
    SOURCES tst_interfaces.cpp
    LIBS lw::core
)

lw_add_test(tst_track_debouncer
    SOURCES tst_track_debouncer.cpp
    LIBS lw::core
)

# Which length and which place are the new song's, in whatever order a player
# says them.
lw_add_test(tst_heard_song
    SOURCES tst_heard_song.cpp
    LIBS lw::core
)

lw_add_test(tst_lrc_parser
    SOURCES tst_lrc_parser.cpp
    LIBS lw::core
)

# When each word of a line is sung: what the file said, or what can be
# worked out from the room the line has.
lw_add_test(tst_lyric_timing
    SOURCES tst_lyric_timing.cpp
    LIBS lw::core
)

lw_add_test(tst_playback_clock
    SOURCES tst_playback_clock.cpp
    LIBS lw::core
)

lw_add_test(tst_offset_providers
    SOURCES tst_offset_providers.cpp
    LIBS lw::core
)

lw_add_test(tst_sync_engine
    SOURCES tst_sync_engine.cpp
    LIBS lw::core
)
