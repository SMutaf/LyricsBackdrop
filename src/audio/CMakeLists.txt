# Listening to the music: the transform, the levels, the beat and the tempo.
#
# No platform calls are made here. Samples arrive from whoever captured them
# and what leaves is numbers, which is why the whole of it can be put through
# a synthetic signal and measured on any machine.
lw_add_module(audio
    SOURCES
        fft.h
        fft.cpp
        input_gain.h
        input_gain.cpp
        audio_analyser.h
        audio_analyser.cpp
        music_state_analyser.h
        music_state_analyser.cpp
        audio_rhythm_source.h
        audio_rhythm_source.cpp
        simulated_rhythm_source.h
        simulated_rhythm_source.cpp
    PUBLIC_LIBS
        Qt6::Core
        lw::core
)
