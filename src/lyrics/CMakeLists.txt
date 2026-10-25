# Title normalizer, provider chain, LRCLIB client and SQLite cache.
# No platform code may appear here.
lw_add_module(lyrics
    SOURCES
        placeholder.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Network
        Qt6::Sql
        lw::core
)
