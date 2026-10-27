# The transform, on signals whose answer is known before it is run.
lw_add_test(tst_fft
    SOURCES tst_fft.cpp
    LIBS lw::audio
)

# The analysis, driven by synthetic music: sines for the levels and the
# bands, pulse trains for the beat and the tempo.
lw_add_test(tst_audio_analyser
    SOURCES tst_audio_analyser.cpp
    LIBS lw::audio lw::core
)

# The beat the editor uses while nothing is playing.
lw_add_test(tst_simulated_rhythm
    SOURCES tst_simulated_rhythm.cpp
    LIBS lw::audio lw::core
)
