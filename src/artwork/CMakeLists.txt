# Covers: a small one made large, on this computer and out of the picture
# itself. Pictures in, pictures out; it knows nothing about songs or players.
lw_add_module(artwork
    SOURCES
        convolution.h
        convolution_plain.cpp
        cover_network.h
        cover_network.cpp
        resample.h
        resample.cpp
        enlarged_cover.h
        enlarged_cover.cpp
        cover_enlarger.h
        cover_enlarger.cpp
        cover_backdrop.h
        cover_backdrop.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Gui
)

# The one file built for processors that have AVX2. The rest of the program is
# built for any, and asks which it is on before calling into it.
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|amd64|x86_64|x64)$")
    target_sources(lw_artwork PRIVATE convolution_avx2.cpp)
    target_compile_definitions(lw_artwork PRIVATE LW_HAS_AVX2_BUILD)
    if(MSVC)
        set_source_files_properties(convolution_avx2.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2")
    else()
        set_source_files_properties(convolution_avx2.cpp PROPERTIES COMPILE_OPTIONS "-mavx2;-mfma")
    endif()
endif()

# What the network has learnt. Written by tools/make_cover_network.py; half
# floats hardly pack, so it is kept as it is and read where it lies.
qt_add_resources(lw_artwork "lw_artwork_network"
    PREFIX "/lw/artwork"
    FILES cover_network.bin
    OPTIONS -no-compress
)
