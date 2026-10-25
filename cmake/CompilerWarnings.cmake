# Shared warning configuration.
#
# Every target in this project links against the `lw_warnings` interface
# library, which turns on a strict warning set and treats warnings as errors.

# CMake puts /W3 in the default MSVC flags; drop it so /W4 below does not
# produce a "overriding /W3" command line warning.
if(MSVC)
    # include() does not open a new scope, so this edits the top level variable.
    string(REGEX REPLACE "/W[0-4] ?" "" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

add_library(lw_warnings INTERFACE)
add_library(lw::warnings ALIAS lw_warnings)

if(MSVC)
    target_compile_options(lw_warnings INTERFACE
        /W4
        /permissive-
        /utf-8
        /Zc:__cplusplus
        /Zc:preprocessor
    )
    if(LW_WARNINGS_AS_ERRORS)
        target_compile_options(lw_warnings INTERFACE /WX)
    endif()
else()
    target_compile_options(lw_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wnon-virtual-dtor
        -Wold-style-cast
        -Wcast-align
        -Woverloaded-virtual
        -Wunused
        -Wformat=2
    )
    if(LW_WARNINGS_AS_ERRORS)
        target_compile_options(lw_warnings INTERFACE -Werror)
    endif()
endif()
