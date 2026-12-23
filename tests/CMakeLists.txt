# The test tree mirrors /src: tests for src/<module> live in tests/<module>.
#
# Every test is a Qt Test executable registered with CTest through
# lw_add_test().

# On Windows the test executables need the Qt DLLs on PATH. Derive the
# directory from the imported Qt6::Core target so no manual setup is needed.
if(WIN32)
    get_target_property(LW_QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION_RELEASE)
    if(NOT LW_QT_CORE_LOCATION)
        get_target_property(LW_QT_CORE_LOCATION Qt6::Core LOCATION)
    endif()
    get_filename_component(LW_QT_BIN_DIR "${LW_QT_CORE_LOCATION}" DIRECTORY)
endif()

function(lw_add_test name)
    cmake_parse_arguments(ARG "" "" "SOURCES;LIBS" ${ARGN})

    qt_add_executable(${name} ${ARG_SOURCES})

    target_link_libraries(${name} PRIVATE
        Qt6::Test
        ${ARG_LIBS}
        lw::warnings
        lw::sanitizers
    )

    set_target_properties(${name} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    add_test(NAME ${name} COMMAND ${name})

    # Qt Test needs an offscreen platform plugin on headless machines.
    set_tests_properties(${name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )

    if(WIN32 AND LW_QT_BIN_DIR)
        set_tests_properties(${name} PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${LW_QT_BIN_DIR}"
        )
    endif()
endfunction()

add_subdirectory(app)
add_subdirectory(artwork)
add_subdirectory(audio)
add_subdirectory(classifier)
add_subdirectory(core)
add_subdirectory(lyrics)
add_subdirectory(notifications)
add_subdirectory(platform)
add_subdirectory(state)
add_subdirectory(style)
add_subdirectory(view)
