# Only Windows places the view itself; elsewhere there is nothing to probe.
if(NOT WIN32)
    return()
endif()

qt_add_executable(desktop-probe
    main.cpp
)

target_compile_definitions(desktop-probe PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(desktop-probe PRIVATE
    Qt6::Gui
    lw::core
    lw::platform
    lw::warnings
    lw::sanitizers
)

set_target_properties(desktop-probe PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
