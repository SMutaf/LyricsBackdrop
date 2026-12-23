# The style document is data and nothing else, so all of it is tested on
# every platform.
lw_add_test(tst_property_schema
    SOURCES tst_property_schema.cpp
    LIBS lw::style
)
# The cards' own table, which the schema has to agree with.
target_compile_definitions(tst_property_schema PRIVATE
    LW_CARD_SPECS="${PROJECT_SOURCE_DIR}/src/view/qml/card_specs.js")

lw_add_test(tst_style_document
    SOURCES tst_style_document.cpp
    LIBS lw::style
)

lw_add_test(tst_style_migration
    SOURCES tst_style_migration.cpp
    LIBS lw::style
)

lw_add_test(tst_style_model
    SOURCES tst_style_model.cpp
    LIBS lw::core lw::style
)

# Reading a colour out of a picture needs the GUI, so this one is a GUI test.
lw_add_test(tst_album_accent
    SOURCES tst_album_accent.cpp
    LIBS Qt6::Gui lw::style
)

# What a scene may hold, and what the music is told to do to it.
lw_add_test(tst_scene_elements
    SOURCES tst_scene_elements.cpp
    LIBS lw::core lw::style
)

# The envelopes: how fast a property reaches the music and how slowly it
# lets go, measured rather than watched.
lw_add_test(tst_reaction_engine
    SOURCES tst_reaction_engine.cpp
    LIBS lw::core lw::style
)

# What the music does to a drop of ink, which is all the engine knows about
# it: the filaments themselves never leave the graphics card.
lw_add_test(tst_ink_flow
    SOURCES tst_ink_flow.cpp
    LIBS lw::core lw::style
)

# A row of bars that measures each band against its own recent loudest, so
# that the treble end moves as much as the bass end.
lw_add_test(tst_spectrum_bars
    SOURCES tst_spectrum_bars.cpp
    LIBS lw::core lw::style
)

# A heart in pixels: that it is a heart, that a beat shakes it and it comes
# home, and that however much flies off it, most of it is always there.
lw_add_test(tst_pixel_heart
    SOURCES tst_pixel_heart.cpp
    LIBS lw::core lw::style
)

lw_add_test(tst_drums_everywhere
    SOURCES tst_drums_everywhere.cpp
    LIBS lw::core lw::style
)

lw_add_test(tst_shadertoy_layer
    SOURCES tst_shadertoy_layer.cpp
    LIBS lw::core lw::style
)
