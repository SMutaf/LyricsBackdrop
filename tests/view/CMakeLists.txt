# Which way the scene draws itself. The choice has to be right on machines
# this suite will never run on, so it is tested as the plain function it is
# rather than by looking at a screen.
lw_add_test(tst_renderer_support
    SOURCES tst_renderer_support.cpp
    LIBS Qt6::Quick lw::view
)

# Finding theme files is the same on every machine, so it is tested
# everywhere even though only an installed copy has such a directory.
lw_add_test(tst_theme_loader
    SOURCES tst_theme_loader.cpp
    LIBS lw::style lw::view
)

lw_add_test(tst_lyrics_view_model
    SOURCES tst_lyrics_view_model.cpp
    LIBS lw::core lw::state lw::style lw::view
)

# This one loads the real QML and measures where it put things. Compiling the
# QML says nothing about layout, and the layout is where the lyrics used to
# run off the screen.
lw_add_test(tst_lyrics_box
    SOURCES tst_lyrics_box.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# Every way the words themselves can be shown, drawn for real: a style whose
# file is missing draws nothing, which is the one thing a registry of files
# can get wrong.
lw_add_test(tst_lyric_styles
    SOURCES tst_lyric_styles.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# The full-screen screens, each of them drawn, and the order of lines and
# silences they all go by.
lw_add_test(tst_screen_view
    SOURCES tst_screen_view.cpp
    LIBS Qt6::Quick lw::core lw::state lw::view
)

# The record: that it is there, the size it was asked for, and that it turns
# while something is playing and stops when nothing is.
lw_add_test(tst_record_view
    SOURCES tst_record_view.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# Ink: where the sheet is, how many filaments it holds, and above all that
# the still sheet is what a machine that cannot simulate shows.
lw_add_test(tst_ink_view
    SOURCES tst_ink_view.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# The ring of smoke: where it stands, how many particles it is made of, and
# above all that the quiet ring is what a machine with no shader shows.
lw_add_test(tst_ring_view
    SOURCES tst_ring_view.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# The concert lights: that they cover the screen, that the heads reach the
# item, that the spot finds the words, and that the quiet rig is what a
# machine with no shader shows.
lw_add_test(tst_lights_view
    SOURCES tst_lights_view.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# The row of bars: where it stands, how wide it is, and that it moves only
# while something is playing.
lw_add_test(tst_spectrum_view
    SOURCES tst_spectrum_view.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# The strings as they are drawn: one wave handed to all of them, and what
# each mode does to its size.
lw_add_test(tst_strings_view
    SOURCES tst_strings_view.cpp
    LIBS Qt6::Quick lw::core lw::state lw::style lw::view
)

# A Shadertoy shader turned into one the graphics device runs: where its
# file is, what goes round it, and that it builds or says why not.
lw_add_test(tst_shadertoy_source
    SOURCES tst_shadertoy_source.cpp
    LIBS Qt6::GuiPrivate lw::view
)
if(WIN32)
    # To compile the HLSL the way Direct3D does when it draws.
    target_link_libraries(tst_shadertoy_source PRIVATE d3dcompiler)
endif()

# The shader item's sizing: how much of the screen it draws at.
lw_add_test(tst_shadertoy_item
    SOURCES tst_shadertoy_item.cpp
    LIBS Qt6::Quick lw::view
)
