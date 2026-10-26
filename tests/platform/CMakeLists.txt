# Only the backend that CMake compiled has tests to run.
if(WIN32)
    lw_add_test(tst_windows_media_source
        SOURCES tst_windows_media_source.cpp
        LIBS lw::core lw::platform
    )
endif()
