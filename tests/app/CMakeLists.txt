lw_add_test(tst_settings
    SOURCES tst_settings.cpp
    LIBS lw::app
)

# Claims real socket names, writes real log files and touches the real login
# entry, putting it back as it was. Those are the parts that can only be
# wrong against a real system.
lw_add_test(tst_app_services
    SOURCES tst_app_services.cpp
    LIBS lw::app lw::core lw::platform
)

# QML is not checked by the compiler, and these windows are opened rarely
# enough that a typo in one could survive a long time.
lw_add_test(tst_qml_compiles
    SOURCES tst_qml_compiles.cpp
    LIBS Qt6::Qml Qt6::Quick lw::app lw::view
)

# The style editor's model: the history behind it and the controls it builds
# out of the schema. Nothing here draws.
lw_add_test(tst_style_editor
    SOURCES tst_style_editor.cpp
    LIBS lw::app lw::style
)

# The themes as files: what is found, what is written and what is said when
# a file cannot be read or kept.
lw_add_test(tst_theme_library
    SOURCES tst_theme_library.cpp
    LIBS lw::app lw::style lw::view
)

# The cards: which theme each one draws, which is marked as the one in use,
# and what saving, importing and exporting come to.
# The album art, written where a view in another process can open it.
lw_add_test(tst_artwork_file
    SOURCES tst_artwork_file.cpp
    LIBS lw::app
)

# The cards for the ways the words can be shown: one per style the schema
# offers, each drawing the look being edited.
lw_add_test(tst_lyric_style_model
    SOURCES tst_lyric_style_model.cpp
    LIBS lw::app lw::style
)

lw_add_test(tst_theme_model
    SOURCES tst_theme_model.cpp
    LIBS lw::app lw::style lw::view
)

# The picture made to be shared: the line in it, its shape, and the file it
# goes into.
lw_add_test(tst_share_picture
    SOURCES tst_share_picture.cpp
    LIBS Qt6::Quick lw::app lw::platform lw::state lw::style
)

# Whether a newer version is recognised as one, asked of a server of the
# test's own.
lw_add_test(tst_update_check
    SOURCES tst_update_check.cpp
    LIBS Qt6::Network lw::app
)

# The window the lyrics on the desktop are in, and how it gets there.
lw_add_test(tst_desktop_view
    SOURCES tst_desktop_view.cpp
    LIBS Qt6::Quick lw::app lw::platform lw::state lw::view
)

# The application's mark, and the icon file made of it.
lw_add_test(tst_app_icon
    SOURCES tst_app_icon.cpp
    LIBS Qt6::Gui lw::app
)
target_compile_definitions(tst_app_icon PRIVATE
    LW_ICON_FILE="${PROJECT_SOURCE_DIR}/src/app/icon/lyricsbackdrop.ico"
)

# The desktop's icons as the preview reads them. Where they are comes from
# the shell; what is asked here is that a row says enough to draw one.
lw_add_test(tst_desktop_icon_model
    SOURCES tst_desktop_icon_model.cpp
    LIBS Qt6::Gui lw::app lw::platform
)

# The window as it is actually built and drawn, section by section.
# Compiling the QML says nothing about whether a binding reads a property
# that exists, and this is the one window the application has.
lw_add_test(tst_main_window
    SOURCES tst_main_window.cpp
    LIBS Qt6::Quick lw::app lw::platform lw::state lw::style lw::view
)

# The preview's loop and what it is made to draw.
lw_add_test(tst_style_preview
    SOURCES tst_style_preview.cpp
    LIBS lw::app lw::style lw::view
)
