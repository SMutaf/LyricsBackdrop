# Helper for declaring a module library target.
#
# Every module is a static library named `lw_<name>` with the alias
# `lw::<name>`. Headers are included with a module-qualified path, for example
# `#include "core/playback_clock.h"`.
#
# Usage:
#   lw_add_module(core
#       SOURCES placeholder.cpp
#       PUBLIC_LIBS Qt6::Core
#       PRIVATE_LIBS lw::state)

function(lw_add_module name)
    cmake_parse_arguments(ARG "" "" "SOURCES;PUBLIC_LIBS;PRIVATE_LIBS" ${ARGN})

    if(NOT ARG_SOURCES)
        message(FATAL_ERROR "lw_add_module(${name}) requires at least one source file")
    endif()

    add_library(lw_${name} STATIC ${ARG_SOURCES})
    add_library(lw::${name} ALIAS lw_${name})

    target_include_directories(lw_${name} PUBLIC "${PROJECT_SOURCE_DIR}/src")

    target_link_libraries(lw_${name}
        PUBLIC
            ${ARG_PUBLIC_LIBS}
            lw::sanitizers
        PRIVATE
            ${ARG_PRIVATE_LIBS}
            lw::warnings
    )

    set_target_properties(lw_${name} PROPERTIES
        OUTPUT_NAME lw_${name}
        POSITION_INDEPENDENT_CODE ON
    )
endfunction()
