# QML lyrics view and theme loading.
lw_add_module(view
    SOURCES
        placeholder.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        lw::state
)
