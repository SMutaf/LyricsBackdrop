# Runs the prebake tool with Qt's own libraries findable, which on Windows
# means Qt's bin directory on the PATH: the build itself does not put it
# there. Called as
#   cmake -DQT_BIN=<dir> -DTOOL=<exe> -DOUT=<dir> -DSOURCES=<a|b|c> -P prebake.cmake
string(REPLACE "|" ";" sources "${SOURCES}")
if(WIN32 OR CMAKE_HOST_WIN32)
    set(ENV{PATH} "${QT_BIN};$ENV{PATH}")
endif()
execute_process(
    COMMAND "${TOOL}" "${OUT}" ${sources}
    RESULT_VARIABLE result
)
if(NOT result EQUAL 0)
    message(FATAL_ERROR "Baking the shipped Shadertoy shaders failed (${result})")
endif()
