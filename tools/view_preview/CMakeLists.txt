qt_add_executable(view-preview
    main.cpp
)

target_compile_definitions(view-preview PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(view-preview PRIVATE
    Qt6::Gui
    Qt6::Quick
    lw::core
    lw::platform
    lw::state
    lw::style
    lw::view
    lw::warnings
    lw::sanitizers
)

set_target_properties(view-preview PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
