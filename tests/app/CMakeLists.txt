lw_add_test(tst_settings
    SOURCES tst_settings.cpp
    LIBS lw::app
)

lw_add_test(tst_search_model
    SOURCES tst_search_model.cpp
    LIBS lw::app lw::lyrics
)

# Claims real socket names, writes real log files and touches the real login
# entry, putting it back as it was. Those are the parts that can only be
# wrong against a real system.
lw_add_test(tst_app_services
    SOURCES tst_app_services.cpp
    LIBS lw::app lw::platform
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
lw_add_test(tst_theme_model
    SOURCES tst_theme_model.cpp
    LIBS lw::app lw::style lw::view
)

# The editor as it is actually built and drawn. Compiling the QML says
# nothing about whether a binding reads a property that exists, and the cards
# are the one place where each item draws a document of its own.
lw_add_test(tst_theme_cards
    SOURCES tst_theme_cards.cpp
    LIBS Qt6::Quick lw::app lw::style lw::view
)

# The preview's loop and what it is made to draw.
lw_add_test(tst_style_preview
    SOURCES tst_style_preview.cpp
    LIBS lw::app lw::style lw::view
)
