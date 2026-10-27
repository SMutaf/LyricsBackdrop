# The style document is data and nothing else, so all of it is tested on
# every platform.
lw_add_test(tst_property_schema
    SOURCES tst_property_schema.cpp
    LIBS lw::style
)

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
    LIBS lw::style
)

# Reading a colour out of a picture needs the GUI, so this one is a GUI test.
lw_add_test(tst_album_accent
    SOURCES tst_album_accent.cpp
    LIBS Qt6::Gui lw::style
)
