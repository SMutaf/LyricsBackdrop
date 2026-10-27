# The style document: the look of the lyrics as data.
#
# It knows nothing about drawing, about files or about the editor. The view
# renders a document, the editor edits one, and both depend on this.
lw_add_module(style
    SOURCES
        album_accent.h
        album_accent.cpp
        property_schema.h
        property_schema.cpp
        style_document.h
        style_document.cpp
        style_migration.h
        style_migration.cpp
        style_model.h
        style_model.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Gui
)
