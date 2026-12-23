qt_add_executable(icon-maker
    main.cpp sample_cover.cpp
)

target_link_libraries(icon-maker PRIVATE
    Qt6::Gui
    lw::app
    lw::style
    lw::warnings
    lw::sanitizers
)

set_target_properties(icon-maker PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
