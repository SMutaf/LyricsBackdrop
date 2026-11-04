# QML lyrics view, and finding the theme files a style document is saved as.
lw_add_module(view
    SOURCES
        theme_loader.h
        theme_loader.cpp
        lyrics_view_model.h
        lyrics_view_model.cpp
        strings_item.h
        strings_item.cpp
        record_item.h
        record_item.cpp
        artwork_backdrop.h
        artwork_backdrop.cpp
        renderer_support.h
        renderer_support.cpp
        scene_materials.h
        scene_materials.cpp
        ring_item.h
        ring_item.cpp
        quiet_ring_item.h
        quiet_ring_item.cpp
        spectrum_item.h
        spectrum_item.cpp
        qml_types.h
        qml_types.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        lw::core
        lw::state
        lw::style
)

# QtQuick.Shapes, which the scene's drawn lines need, is a QML module rather
# than something to link: it arrives with Qt and the engine loads it when the
# import is read. The QML compile test is what says it is there.

# The QML and the default theme are compiled in rather than installed next to
# the binary: the view has to work from a build directory, and on KDE it is
# loaded inside the desktop shell, where there is no application directory to
# look beside.
qt_add_resources(lw_view "lw_view_qml"
    PREFIX "/lw/view"
    BASE "qml"
    FILES
        qml/LyricsView.qml
        qml/LyricsLine.qml
        qml/SceneElements.qml
        qml/SoftShadow.qml
        qml/StatusOverlay.qml
        qml/LyricStyleHost.qml
        qml/lyricstyles/StyledLine.qml
        qml/lyricstyles/StyledWord.qml
        qml/lyricstyles/ListStyle.qml
        qml/lyricstyles/KaraokeStyle.qml
        qml/lyricstyles/TypewriterStyle.qml
        qml/lyricstyles/SingleLineStyle.qml
        qml/lyricstyles/WordPopStyle.qml
        qml/lyricstyles/CompositionStyle.qml
        qml/lyricstyles/FadeStyle.qml
)

# The presets are compiled in for the same reason: a card for each of them
# has to be there on a machine where nothing was installed beside the binary.
qt_add_resources(lw_view "lw_view_themes"
    PREFIX "/lw/themes"
    BASE "${PROJECT_SOURCE_DIR}/themes"
    FILES
        "${PROJECT_SOURCE_DIR}/themes/default.json"
        "${PROJECT_SOURCE_DIR}/themes/sidebar.json"
        "${PROJECT_SOURCE_DIR}/themes/cinema.json"
        "${PROJECT_SOURCE_DIR}/themes/quiet.json"
        "${PROJECT_SOURCE_DIR}/themes/spotlight.json"
        "${PROJECT_SOURCE_DIR}/themes/poster.json"
        "${PROJECT_SOURCE_DIR}/themes/three-lines.json"
        "${PROJECT_SOURCE_DIR}/themes/vinyl.json"
        "${PROJECT_SOURCE_DIR}/themes/spectrum.json"
        "${PROJECT_SOURCE_DIR}/themes/halo.json"
)

# Shaders of our own, baked to the form the scene graph loads. Only where the
# kit has the tool to bake them: without it the scene draws the way it drew
# before there were any, which is also what happens at run time on a machine
# whose renderer cannot run them.
if(TARGET Qt6::ShaderTools)
    # The vertex shaders are baked batchable as well as plain. The scene
    # graph merges nodes that can be merged and then asks for that form of
    # the shader; without it the pipeline cannot be built and the row draws
    # nothing at all.
    qt_add_shaders(lw_view "lw_view_vertex_shaders"
        BATCHABLE
        PREFIX "/lw/view"
        BASE "shaders"
        FILES
            shaders/bar.vert
            shaders/string.vert
            shaders/ring.vert
    )

    qt_add_shaders(lw_view "lw_view_fragment_shaders"
        PREFIX "/lw/view"
        BASE "shaders"
        FILES
            shaders/bar.frag
            shaders/string.frag
            shaders/sheen.frag
            shaders/shadow.frag
            shaders/ring.frag
    )

    target_compile_definitions(lw_view PUBLIC LW_HAS_SHADERS)
endif()
