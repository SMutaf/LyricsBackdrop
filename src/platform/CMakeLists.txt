# Platform backends. Exactly one is compiled into the `lw_platform` target;
# the selection happens here and nowhere else.

if(WIN32)
    set(LW_PLATFORM_SOURCES windows/placeholder.cpp)
    set(LW_PLATFORM_LIBS Qt6::Core Qt6::Gui lw::core)
elseif(UNIX AND NOT APPLE)
    set(LW_PLATFORM_SOURCES linux/placeholder.cpp)
    set(LW_PLATFORM_LIBS Qt6::Core Qt6::Gui Qt6::DBus lw::core)
else()
    message(FATAL_ERROR
        "Unsupported platform: only Windows and Linux are supported for now.")
endif()

lw_add_module(platform
    SOURCES
        ${LW_PLATFORM_SOURCES}
    PUBLIC_LIBS
        ${LW_PLATFORM_LIBS}
)

# platform/kde holds the Plasma wallpaper plugin (QML). It is packaged rather
# than compiled, so it has no target yet.
