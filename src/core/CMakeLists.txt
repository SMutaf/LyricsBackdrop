# Models, interfaces, LRC parser, clock, sync engine and offsets.
# No platform code may appear here.
lw_add_module(core
    SOURCES
        enums.h
        track_info.h
        lyrics_line.h
        lyrics_document.h
        lyrics_document.cpp
        lyrics_result.h
        status_event.h
        i_clock.h
        i_media_source.h
        i_lyrics_provider.h
        i_offset_provider.h
        monotonic_clock.h
        monotonic_clock.cpp
        fake_clock.h
        fake_clock.cpp
        track_debouncer.h
        track_debouncer.cpp
    PUBLIC_LIBS
        Qt6::Core
)
