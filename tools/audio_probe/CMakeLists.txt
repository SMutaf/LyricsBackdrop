qt_add_executable(audio-probe
    main.cpp
)

target_compile_definitions(audio-probe PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(audio-probe PRIVATE
    Qt6::Core
    lw::audio
    lw::core
    lw::platform
    lw::warnings
    lw::sanitizers
)

set_target_properties(audio-probe PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
