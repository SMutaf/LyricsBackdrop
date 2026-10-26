qt_add_executable(media-monitor
    main.cpp
)

target_compile_definitions(media-monitor PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(media-monitor PRIVATE
    Qt6::Core
    lw::core
    lw::platform
    lw::warnings
    lw::sanitizers
)

set_target_properties(media-monitor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
