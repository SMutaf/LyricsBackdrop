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

# A record that winds up and runs down. All numbers, so it runs anywhere.
lw_add_test(tst_spinning_record
    SOURCES tst_spinning_record.cpp
    LIBS lw::style
)

# One wave drawn several times, and what the music does to its size. All
# numbers, so it runs anywhere.
lw_add_test(tst_wave_strings
    SOURCES tst_wave_strings.cpp
    LIBS lw::core lw::style
)

# What the music does to a drop of ink, which is all the engine knows about
# it: the filaments themselves never leave the graphics card.
lw_add_test(tst_ink_flow
    SOURCES tst_ink_flow.cpp
    LIBS lw::core lw::style
)

# A ring of smoke, as the handful of numbers it really is: what the music
# does to it, and what it does on its own.
lw_add_test(tst_particle_ring
    SOURCES tst_particle_ring.cpp
    LIBS lw::core lw::style
)

# A concert rig, as the numbers it hands the shader, and above all the
# safety rules on the blinder that no setting and no music reaches past.
lw_add_test(tst_concert_lights
    SOURCES tst_concert_lights.cpp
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

lw_add_test(tst_shadertoy_and_bloom
    SOURCES tst_shadertoy_and_bloom.cpp
    LIBS lw::core lw::style
)
