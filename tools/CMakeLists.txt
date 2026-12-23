# Developer tools. They are not part of the application and are not shipped;
# they exist so each module can be verified by hand as it is written.

add_subdirectory(media_monitor)
add_subdirectory(lyrics_monitor)
add_subdirectory(view_preview)
add_subdirectory(desktop_probe)
add_subdirectory(audio_probe)

# Draws a theme on the graphics card without a window, so that an effect
# the test suite cannot reach can still be looked at.
add_subdirectory(ink_preview)

# Writes the icon files and the sample cover from the one drawing of the mark.
add_subdirectory(icon_maker)
