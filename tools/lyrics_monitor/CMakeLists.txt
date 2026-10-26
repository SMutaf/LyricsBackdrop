qt_add_executable(lyrics-monitor
    main.cpp
)

target_compile_definitions(lyrics-monitor PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(lyrics-monitor PRIVATE
    Qt6::Core
    lw::classifier
    lw::core
    lw::lyrics
    lw::notifications
    lw::platform
    lw::state
    lw::warnings
    lw::sanitizers
)

set_target_properties(lyrics-monitor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
