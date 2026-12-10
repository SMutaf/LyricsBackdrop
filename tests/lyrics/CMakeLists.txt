lw_add_test(tst_title_normalizer
    SOURCES tst_title_normalizer.cpp
    LIBS lw::core lw::lyrics
)

lw_add_test(tst_lrclib_response
    SOURCES tst_lrclib_response.cpp
    LIBS lw::core lw::lyrics
)

lw_add_test(tst_lrclib_client
    SOURCES tst_lrclib_client.cpp
    LIBS lw::core lw::lyrics Qt6::Network
)

lw_add_test(tst_netease_response
    SOURCES tst_netease_response.cpp
    LIBS lw::core lw::lyrics
)

lw_add_test(tst_lyrics_score
    SOURCES tst_lyrics_score.cpp
    LIBS lw::core lw::lyrics
)

lw_add_test(tst_parallel_aggregator
    SOURCES tst_parallel_aggregator.cpp
    LIBS lw::core lw::lyrics
)

lw_add_test(tst_lyrics_cache
    SOURCES tst_lyrics_cache.cpp
    LIBS lw::core lw::lyrics
)

lw_add_test(tst_provider_chain
    SOURCES tst_provider_chain.cpp
    LIBS lw::core lw::lyrics
)

lw_add_test(tst_artwork_lookup
    SOURCES tst_artwork_lookup.cpp
    LIBS lw::core lw::lyrics Qt6::Network
)
