# Music versus non-music classification and the MusicBrainz client.
#
# It depends on lyrics for the title normalizer: a channel name and a cleaned
# up song name must be recognised identically here and when searching, and
# duplicating either rule is how the two would drift apart.
lw_add_module(classifier
    SOURCES
        content_class.h
        i_music_lookup.h
        classification_rules.h
        classification_rules.cpp
        request_throttle.h
        request_throttle.cpp
        musicbrainz_response.h
        musicbrainz_response.cpp
        musicbrainz_client.h
        musicbrainz_client.cpp
        content_classifier.h
        content_classifier.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Network
        lw::core
        lw::lyrics
)

# MusicBrainz requires a User-Agent naming the application and its version.
target_compile_definitions(lw_classifier PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)
