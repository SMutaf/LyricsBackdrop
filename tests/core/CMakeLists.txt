lw_add_test(tst_models
    SOURCES tst_models.cpp
    LIBS lw::core
)

lw_add_test(tst_clock
    SOURCES tst_clock.cpp
    LIBS lw::core
)

lw_add_test(tst_interfaces
    SOURCES tst_interfaces.cpp
    LIBS lw::core
)

lw_add_test(tst_track_debouncer
    SOURCES tst_track_debouncer.cpp
    LIBS lw::core
)
