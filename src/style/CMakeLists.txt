# The scene document: what is drawn, as data, and what the music does to it.
#
# It knows nothing about drawing, about files or about the editor. The view
# renders a document, the editor edits one, and both depend on this. The one
# thing it does know about is the shape of a rhythm frame, because a
# reaction is written in terms of it.
lw_add_module(style
    SOURCES
        album_accent.h
        album_accent.cpp
        property_schema.h
        property_schema.cpp
        path_points.h
        path_points.cpp
        wave_strings.h
        wave_strings.cpp
        spinning_record.h
        spinning_record.cpp
        spectrum_bars.h
        spectrum_bars.cpp
        particle_ring.h
        particle_ring.cpp
        ink_flow.h
        ink_flow.cpp
        concert_lights.h
        drum_hits.h
        concert_lights.cpp
        pixel_heart.h
        pixel_heart.cpp
        shadertoy_clock.h
        shadertoy_clock.cpp
        scene_element_model.h
        scene_element_model.cpp
        reaction.h
        reaction.cpp
        reaction_engine.h
        reaction_engine.cpp
        style_document.h
        style_document.cpp
        style_migration.h
        style_migration.cpp
        style_model.h
        style_model.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Gui
        lw::core
)
