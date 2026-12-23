qt_add_executable(ink-preview
    main.cpp
    test_track.h
    test_track.cpp
)

target_compile_definitions(ink-preview PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

# It drives the graphics device directly to read a frame back off it, which
# is the same private header the ink itself needs.
target_link_libraries(ink-preview PRIVATE
    Qt6::Gui
    Qt6::GuiPrivate
    Qt6::Quick
    lw::artwork
    lw::audio
    lw::core
    lw::state
    lw::style
    lw::view
    lw::warnings
    lw::sanitizers
)

set_target_properties(ink-preview PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
