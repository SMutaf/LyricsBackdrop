# Optional AddressSanitizer / UndefinedBehaviorSanitizer support.
#
# Enabled with -DLW_ENABLE_SANITIZERS=ON. Intended for Debug builds on Linux
# with GCC or Clang; it is a no-op elsewhere so the option can stay in presets.

add_library(lw_sanitizers INTERFACE)
add_library(lw::sanitizers ALIAS lw_sanitizers)

if(LW_ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND NOT MSVC)
        target_compile_options(lw_sanitizers INTERFACE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -fno-sanitize-recover=undefined
        )
        target_link_options(lw_sanitizers INTERFACE
            -fsanitize=address,undefined
        )
        message(STATUS "Sanitizers enabled: address, undefined")
    else()
        message(WARNING
            "LW_ENABLE_SANITIZERS is ON but the current compiler "
            "(${CMAKE_CXX_COMPILER_ID}) is not supported; ignoring.")
    endif()
endif()
