# Platform backends. Exactly one is compiled into the `lw_platform` target;
# the selection happens here and nowhere else.
#
# player_selector, plasma_wallpaper_config and safe_area are the exceptions
# below: all three are policy and arithmetic with no platform calls in them,
# so they are built everywhere and tested on every platform.
set(LW_PLATFORM_SOURCES
    media_source_factory.h
    wallpaper_host_factory.h
    i_autostart.h
    i_desktop_icons.h
    i_wallpaper_host.h
    player_selector.h
    player_selector.cpp
    safe_area.h
    safe_area.cpp
    plasma_wallpaper_config.h
    plasma_wallpaper_config.cpp
)

if(WIN32)
    list(APPEND LW_PLATFORM_SOURCES
        windows/media_source_factory_windows.cpp
        windows/windows_media_source.h
        windows/windows_media_source.cpp
        windows/wallpaper_host_factory_windows.cpp
        windows/autostart_windows.cpp
        windows/desktop_hierarchy.h
        windows/desktop_hierarchy.cpp
        windows/desktop_icon_area.h
        windows/desktop_icon_area.cpp
        windows/windows_desktop_icons.h
        windows/windows_desktop_icons.cpp
        windows/windows_shell_watcher.h
        windows/windows_shell_watcher.cpp
        windows/windows_wallpaper_reader.h
        windows/windows_wallpaper_reader.cpp
        windows/fullscreen_watcher.h
        windows/fullscreen_watcher.cpp
        windows/windows_wallpaper_host.h
        windows/windows_wallpaper_host.cpp
    )
    set(LW_PLATFORM_LIBS Qt6::Core Qt6::Gui lw::core)
elseif(UNIX AND NOT APPLE)
    list(APPEND LW_PLATFORM_SOURCES
        linux/media_source_factory_linux.cpp
        linux/mpris_player.h
        linux/mpris_player.cpp
        linux/mpris_media_source.h
        linux/mpris_media_source.cpp
        linux/wallpaper_host_factory_linux.cpp
        linux/kde_wallpaper_host.h
        linux/kde_wallpaper_host.cpp
        linux/autostart_linux.cpp
        linux/desktop_icons_linux.cpp
    )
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

if(WIN32)
    # C++/WinRT reaches the Windows Runtime through this umbrella import
    # library, which ships with the Windows SDK.
    target_link_libraries(lw_platform PRIVATE WindowsApp)

    # windows.h arrives with the WinRT headers; both of these keep it from
    # redefining names the rest of the code uses.
    target_compile_definitions(lw_platform PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )
endif()

# The Plasma wallpaper plugin is a library of its own that the desktop shell
# loads, rather than something the application links, so it is built beside
# the module rather than into it.
if(UNIX AND NOT APPLE)
    add_subdirectory(kde)
endif()
