cmake_minimum_required(VERSION 3.22)

project(lyrics-wallpaper
    VERSION 0.1.0
    DESCRIPTION "Time-synced lyrics rendered on the desktop wallpaper"
    HOMEPAGE_URL "https://github.com/SMutaf/lyrics-wallpaper"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(LW_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(LW_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(LW_BUILD_TESTS "Build the test suite" ON)
option(LW_BUILD_TOOLS "Build the developer debug tools" ON)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
include(CompilerWarnings)
include(Sanitizers)
include(LwModule)

# Widgets is needed for one thing only: the tray icon and its menu, which
# have no equivalent anywhere else in Qt.
set(LW_QT_COMPONENTS Core Gui Quick QuickControls2 Network Sql Widgets)
if(LW_BUILD_TESTS)
    list(APPEND LW_QT_COMPONENTS Test)
endif()
if(UNIX AND NOT APPLE)
    list(APPEND LW_QT_COMPONENTS DBus)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS ${LW_QT_COMPONENTS})

# Shaders of our own, where the kit has the tool to bake them. It is not
# required: without it the scene draws the way it drew before shaders, which
# is the same path taken at run time on a machine whose renderer cannot run
# them anyway.
find_package(Qt6 6.5 QUIET OPTIONAL_COMPONENTS ShaderTools)

if(TARGET Qt6::ShaderTools)
    message(STATUS "Shaders: baked with qsb")
else()
    message(STATUS "Shaders: not built (Qt Shader Tools is not installed)")
endif()

qt_standard_project_setup(REQUIRES 6.5)

# Qt is used under the LGPL, so it must be linked dynamically.
if(DEFINED QT6_IS_SHARED_LIBS_BUILD AND NOT QT6_IS_SHARED_LIBS_BUILD)
    message(FATAL_ERROR "This project links Qt dynamically (LGPL); a static Qt build was found.")
endif()

add_subdirectory(src)

if(LW_BUILD_TOOLS)
    add_subdirectory(tools)
endif()

if(LW_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Installing. The destinations follow the platform's conventions, which is
# what lets a distribution package this without patching anything; see
# docs/packaging.md.
include(GNUInstallDirs)

install(TARGETS lyrics-wallpaper
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
    BUNDLE DESTINATION .)

# Themes are data the user may add to, so they go where data goes rather than
# beside the binary. The application also carries a copy of the default theme
# inside it, so it draws something even when nothing is installed.
install(DIRECTORY themes/
    DESTINATION "${CMAKE_INSTALL_DATADIR}/lyrics-wallpaper/themes"
    FILES_MATCHING PATTERN "*.json")

if(UNIX AND NOT APPLE)
    # So the application appears in the launcher rather than only in a
    # terminal.
    install(FILES packaging/lyrics-wallpaper.desktop
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
endif()

message(STATUS "lyrics-wallpaper ${PROJECT_VERSION}")
message(STATUS "  Qt version:        ${Qt6_VERSION}")
message(STATUS "  Build type:        ${CMAKE_BUILD_TYPE}")
message(STATUS "  Warnings as errors: ${LW_WARNINGS_AS_ERRORS}")
message(STATUS "  Sanitizers:        ${LW_ENABLE_SANITIZERS}")
message(STATUS "  Tests:             ${LW_BUILD_TESTS}")
message(STATUS "  Tools:             ${LW_BUILD_TOOLS}")
