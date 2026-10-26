lw_add_test(tst_theme
    SOURCES tst_theme.cpp
    LIBS lw::view
)

lw_add_test(tst_lyrics_view_model
    SOURCES tst_lyrics_view_model.cpp
    LIBS lw::core lw::state lw::view
)
