# Composition root: the only place that creates modules and wires them
# together. It also owns the tray icon, settings window and settings storage.

qt_add_executable(lyrics-wallpaper
    main.cpp
)

target_compile_definitions(lyrics-wallpaper PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(lyrics-wallpaper PRIVATE
    Qt6::Core
    Qt6::Gui
    lw::core
    lw::state
    lw::lyrics
    lw::classifier
    lw::notifications
    lw::platform
    lw::view
    lw::warnings
    lw::sanitizers
)

set_target_properties(lyrics-wallpaper PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
