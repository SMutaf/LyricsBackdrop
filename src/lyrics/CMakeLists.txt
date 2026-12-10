# Title normalizer, the lyrics sources and how their answers are chosen
# between, and the SQLite cache. No platform code may appear here.
lw_add_module(lyrics
    SOURCES
        title_normalizer.h
        title_normalizer.cpp
        lrclib_response.h
        lrclib_response.cpp
        lrclib_client.h
        lrclib_client.cpp
        netease_response.h
        netease_response.cpp
        netease_client.h
        netease_client.cpp
        lyrics_score.h
        lyrics_score.cpp
        parallel_aggregator.h
        parallel_aggregator.cpp
        lyrics_cache.h
        lyrics_cache.cpp
        caching_lyrics_provider.h
        caching_lyrics_provider.cpp
        provider_chain.h
        provider_chain.cpp
        artwork_lookup.h
        artwork_lookup.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Network
        Qt6::Sql
        lw::core
)

# The LRCLIB client identifies the application and its version in every
# request, as the service asks callers to do.
target_compile_definitions(lw_lyrics PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)
