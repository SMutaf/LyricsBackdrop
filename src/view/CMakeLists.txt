# QML lyrics view, and finding the theme files a style document is saved as.
lw_add_module(view
    SOURCES
        theme_loader.h
        theme_loader.cpp
        lyrics_view_model.h
        lyrics_view_model.cpp
        renderer_support.h
        renderer_support.cpp
        pixel_ratio.h
        pixel_ratio.cpp
        scene_materials.h
        scene_materials.cpp
        ink_item.h
        ink_item.cpp
        quiet_ink_item.h
        quiet_ink_item.cpp
        pixel_heart_item.h
        pixel_heart_item.cpp
        shadertoy_source.h
        shadertoy_source.cpp
        shadertoy_item.h
        shadertoy_item.cpp
        spectrum_item.h
        spectrum_item.cpp
        spectrum_glass_item.h
        spectrum_glass_item.cpp
        spectrum_light_item.h
        spectrum_light_item.cpp
        word_dust_item.h
        word_dust_item.cpp
        flat_shapes.h
        flat_shapes.cpp
        fish_item.h
        fish_item.cpp
        dust_item.h
        dust_item.cpp
        statue.h
        statue.cpp
        statue_item.h
        statue_item.cpp
        wallpaper_picture.h
        wallpaper_picture.cpp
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

# The ink keeps where its filaments are in float textures it swaps between
# frames, which means driving the graphics device directly rather than
# through the scene graph. QQuickRhiItem is the public way in, and the
# header it hands over, rhi/qrhi.h, lives in Qt's private include path.
# Qt holds it compatible within a minor series and no further, which is the
# price of a simulation that stays on the card.
target_link_libraries(lw_view PRIVATE Qt6::GuiPrivate)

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
        qml/ScreenView.qml
        qml/screens/ScreenSong.qml
        qml/screens/Turn.qml
        qml/screens/Said.qml
        qml/screens/Words.qml
        qml/screens/Digits.qml
        qml/screens/Poster.qml
        qml/screens/Sleeve.qml
        qml/screens/CoverPlain.qml
        qml/screens/CoverCard.qml
        qml/screens/CoverRecord.qml
        qml/screens/CoverDots.qml
        qml/screens/CoverColours.qml
        qml/screens/Tiles.qml
        qml/screens/Shade.qml
        qml/screens/Soft.qml
        qml/screens/Plate.qml
        qml/screens/Print.qml
        qml/screens/Fitted.qml
        qml/screens/Belt.qml
        qml/screens/Gatefold.qml
        qml/screens/Shadow.qml
        qml/screens/Cue.qml
        qml/screens/Bars.qml
        qml/screens/Arcs.qml
        qml/screens/Stripes.qml
        qml/screens/Smoke.qml
        qml/screens/SongClock.qml
        qml/screens/smoke.js
        qml/screens/Fish.qml
        qml/screens/Statue.qml
        qml/screens/statue.js
        qml/screens/Kaleidoscope.qml
        qml/screens/Titles.qml
        qml/screens/Inside.qml
        qml/screens/Crowd.qml
        qml/screens/Eclipse.qml
        qml/screens/Pool.qml
        qml/screens/Reed.qml
        qml/screens/Sky.qml
        qml/screens/Pull.qml
        qml/screens/Label.qml
        qml/screens/Blocks.qml
        qml/screens/Copy.qml
        qml/screens/Spray.qml
        qml/screens/Chant.qml
        qml/screens/Side.qml
        qml/screens/Halves.qml
        qml/screens/Flap.qml
        qml/screens/Desk.qml
        qml/screens/Cover.qml
        qml/screens/Ink.qml
        qml/screens/Night.qml
        qml/screens/Horizon.qml
        qml/screens/board.js
        qml/screens/holes.js
        qml/screens/titles.js
        qml/screens/screens.js
        qml/CardCover.qml
        qml/CardShape.qml
        qml/CardBands.qml
        qml/CardLevel.qml
        qml/CardTape.qml
        qml/CardTapeClear.qml
        qml/CardCyberShard.qml
        qml/CardCyberSign.qml
        qml/CardTapePocket.qml
        qml/CardReel.qml
        qml/CardPlayer.qml
        qml/CardCapsule.qml
        qml/CardCapsuleClassic.qml
        qml/CardFestival.qml
        qml/CardSwiss.qml
        qml/CardFloat.qml
        qml/CardMarquee.qml
        qml/CardLetterpress.qml
        qml/CardJukebox.qml
        qml/CardZine.qml
        qml/CardPsych.qml
        qml/CardPalette.qml
        qml/CardSeven.qml
        qml/CardSheet.qml
        qml/SolidBody.qml
        qml/CardMinimal.qml
        qml/CardTicket.qml
        qml/CardCinema.qml
        qml/CardCyber.qml
        qml/CardBooklet.qml
        qml/CardAura.qml
        qml/CardGradient.qml
        qml/CardField.qml
        qml/CardGlow.qml
        qml/CardRim.qml
        qml/CardGlass.qml
        qml/GlassPane.qml
        qml/CardSong.qml
        qml/CardVinyl.qml
        qml/CardPlate.qml
        qml/CardType.qml
        qml/CardPaper.qml
        qml/CardPrint.qml
        qml/CardClock.qml
        qml/CardFill.qml
        qml/CardInk.qml
        qml/CardSheen.qml
        qml/CardEdge.qml
        qml/CardLine.qml
        qml/CardVeil.qml
        qml/CardArc.qml
        qml/CardPolaroid.qml
        qml/CardCinemaWide.qml
        qml/CardLed.qml
        qml/CardTerminal.qml
        qml/CardPocket.qml
        qml/CardStrip.qml
        qml/CardBrutal.qml
        qml/CardNewspaper.qml
        qml/DotMatrix.qml
        qml/card_specs.js
        qml/dotletters.js
        qml/LyricCard.qml
        qml/LyricsLine.qml
        qml/SceneElements.qml
        qml/InkBeatMeter.qml
        qml/SoftShadow.qml
        qml/SpectrumDevice.qml
        qml/CardShadow.qml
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
        qml/lyricstyles/DepthStyle.qml
        qml/lyricstyles/SpotlightStyle.qml
        qml/lyricstyles/SubtitleStyle.qml
        qml/lyricstyles/TwoLineStyle.qml
        qml/lyricstyles/FocusStyle.qml
        qml/lyricstyles/StackStyle.qml
        qml/lyricstyles/ChatStyle.qml
        qml/lyricstyles/PosterStyle.qml
        qml/lyricstyles/FlapStyle.qml
        qml/lyricstyles/NeonStyle.qml
        qml/lyricstyles/linestyle.js
        qml/lyricstyles/StretchedText.qml
        qml/lyricstyles/ThroughText.qml
        qml/lyricstyles/OutlineText.qml
        qml/lyricstyles/SlabStyle.qml
        qml/lyricstyles/TowerStyle.qml
        qml/lyricstyles/KeywordStyle.qml
        qml/lyricstyles/CutoutStyle.qml
        qml/lyricstyles/RailStyle.qml
        qml/lyricstyles/WallStyle.qml
        qml/lyricstyles/SwissStyle.qml
        qml/lyricstyles/CreditsStyle.qml
        qml/lyricstyles/InvertedStyle.qml
        qml/lyricstyles/SplitStyle.qml
        qml/lyricstyles/RansomStyle.qml
        qml/lyricstyles/GhostStyle.qml
        qml/lyricstyles/RedactedStyle.qml
        qml/lyricstyles/HighlighterStyle.qml
        qml/lyricstyles/EchoStyle.qml
        qml/lyricstyles/FoldStyle.qml
        qml/lyricstyles/LeadStyle.qml
        qml/lyricstyles/SetStyle.qml
        qml/lyricstyles/BoardStyle.qml
        qml/lyricstyles/StripsStyle.qml
        qml/lyricstyles/singing.js
        qml/lyricstyles/Sung.qml
        qml/lyricstyles/SungLine.qml
        qml/lyricstyles/SungWord.qml
        qml/lyricstyles/SungCover.qml
        qml/lyricstyles/SungSides.qml
        qml/lyricstyles/MessagesStyle.qml
        qml/lyricstyles/NoticesStyle.qml
        qml/lyricstyles/ImpactStyle.qml
        qml/lyricstyles/SharpenStyle.qml
        qml/lyricstyles/MuralStyle.qml
        qml/lyricstyles/LensStyle.qml
        qml/lyricstyles/SingalongStyle.qml
        qml/lyricstyles/SketchStyle.qml
        qml/lyricstyles/GlideStyle.qml
        qml/lyricstyles/DustStyle.qml
        qml/lyricstyles/CarouselStyle.qml
        qml/lyricstyles/ClotheslineStyle.qml
        qml/lyricstyles/SwellStyle.qml
        qml/lyricstyles/HingeStyle.qml
        qml/lyricstyles/RippleStyle.qml
        qml/lyricstyles/BorrowStyle.qml
        qml/lyricstyles/TelescopeStyle.qml
        qml/lyricstyles/DriftStyle.qml
        qml/lyricstyles/RibbonStyle.qml
        qml/lyricstyles/BalanceStyle.qml
        qml/lyricstyles/PartingStyle.qml
        qml/lyricstyles/DialStyle.qml
        qml/fonts/Jersey10-Regular.ttf
        qml/fonts/Micro5-Regular.ttf
        qml/fonts/CaveatBrush-Regular.ttf
        qml/fonts/AbrilFatface-Regular.ttf
        qml/fonts/ArchivoBlack-Regular.ttf
        qml/fonts/Bungee-Regular.ttf
        qml/fonts/Monoton-Regular.ttf
        qml/fonts/Oswald-Variable.ttf
        qml/fonts/PlayfairDisplay-Variable.ttf
        qml/fonts/Shrikhand-Regular.ttf
        qml/fonts/SpaceMono-Regular.ttf
        qml/fonts/SpaceMono-Bold.ttf
        qml/fonts/SpecialElite-Regular.ttf
)

# The Shadertoy shaders that come with the application, named in a layer as
# builtin:spectrum and so on. The source is kept, and a baked copy of each is
# made further down where the kit can bake.
set(lw_shadertoy_files
        shadertoy/spectrum.glsl
        shadertoy/orb_glass_sim.glsl
        shadertoy/orb_glass.glsl
        shadertoy/orb_bubble_sim.glsl
        shadertoy/orb_bubble.glsl
        shadertoy/orb_metal_sim.glsl
        shadertoy/orb_metal.glsl
        shadertoy/orb_threads_sim.glsl
        shadertoy/orb_threads.glsl
        shadertoy/field_sim.glsl
        shadertoy/field.glsl
        shadertoy/stage_sim.glsl
        shadertoy/cover_lens.glsl
        shadertoy/silk.glsl
        shadertoy/block_heart.glsl
        shadertoy/sound_sea_sim.glsl
        shadertoy/sound_sea.glsl
)
# Parts that several of them put in with #include: no shaders by themselves,
# so there is nothing to bake of them.
set(lw_shadertoy_parts
        shadertoy/orb_song.glsl
        shadertoy/orb_song_sim.glsl
        shadertoy/orb_room.glsl
)
qt_add_resources(lw_view "lw_view_shadertoy"
    PREFIX "/lw/shadertoy"
    BASE "shadertoy"
    FILES ${lw_shadertoy_files} ${lw_shadertoy_parts}
)

# The presets are compiled in for the same reason: a card for each of them
# has to be there on a machine where nothing was installed beside the binary.
qt_add_resources(lw_view "lw_view_themes"
    PREFIX "/lw/themes"
    BASE "${PROJECT_SOURCE_DIR}/themes"
    FILES
        "${PROJECT_SOURCE_DIR}/themes/default.json"
        "${PROJECT_SOURCE_DIR}/themes/spectrum.json"
        "${PROJECT_SOURCE_DIR}/themes/spectrum_device.json"
        "${PROJECT_SOURCE_DIR}/themes/filaments.json"
        "${PROJECT_SOURCE_DIR}/themes/pixel_heart.json"
        "${PROJECT_SOURCE_DIR}/themes/orb.json"
        "${PROJECT_SOURCE_DIR}/themes/fish.json"
        "${PROJECT_SOURCE_DIR}/themes/particle_field.json"
        "${PROJECT_SOURCE_DIR}/themes/cover_lens.json"
        "${PROJECT_SOURCE_DIR}/themes/silk.json"
        "${PROJECT_SOURCE_DIR}/themes/block_heart.json"
        "${PROJECT_SOURCE_DIR}/themes/sound_sea.json"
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
    qt_add_shaders(lw_view "lw_view_material_shaders"
        BATCHABLE
        PREFIX "/lw/view"
        BASE "shaders"
        FILES
            shaders/bar.vert
            shaders/glass_bar.vert
            shaders/screen_round.vert
    )

    # The ink's vertex shaders are not a material's, so they are baked
    # plain: nothing merges them and the batchable form would be a second
    # copy of each for nothing.
    qt_add_shaders(lw_view "lw_view_shaders"
        PREFIX "/lw/view"
        BASE "shaders"
        FILES
            shaders/bar.frag
            shaders/glass_bar.frag
            shaders/sheen.frag
            shaders/shadow.frag
            shaders/ink_quad.vert
            shaders/ink_line.vert
            shaders/statue.vert
            shaders/statue.frag
            shaders/ink_sim.frag
            shaders/ink_history.frag
            shaders/ink_line.frag
            shaders/ink_fade.frag
            shaders/ink_veil.frag
            shaders/ink_contrast.frag
            shaders/card_glass.frag
            shaders/card_melt.frag
            shaders/card_rim.frag
            shaders/card_turntable.frag
            shaders/card_tonearm.frag
            shaders/card_field.frag
            shaders/card_glow.frag
            shaders/card_film.frag
            shaders/card_swirl.frag
            shaders/card_ring.frag
            shaders/card_paper.frag
            shaders/card_print.frag
            shaders/card_ink.frag
            shaders/card_sheen.frag
            shaders/card_edge.frag
            shaders/card_veil.frag
            shaders/card_metal.frag
            shaders/card_disc.frag
            shaders/card_pack.frag
            shaders/card_bulbs.frag
            shaders/card_dusk.frag
            shaders/card_neon.frag
            shaders/card_hex.frag
            shaders/card_steps.frag
            shaders/soft_dim.frag
            shaders/dot_matrix.frag
            shaders/led_board.frag
            shaders/text_through.frag
            shaders/text_outline.frag
            shaders/screen_bars.frag
            shaders/screen_arcs.frag
            shaders/screen_shadow.frag
            shaders/screen_words.frag
            shaders/screen_dial.frag
            shaders/screen_window.frag
            shaders/screen_dots.frag
            shaders/screen_drop.frag
            shaders/word_lens.frag
            shaders/word_glide.frag
            shaders/word_cloth.frag
            shaders/word_sides.frag
            shaders/word_rope.frag
            shaders/screen_soft.frag
            shaders/screen_cloud.frag
            shaders/screen_page.frag
            shaders/screen_stencil.frag
            shaders/screen_stripes.frag
            shaders/screen_tiles.frag
            shaders/screen_eclipse.frag
            shaders/screen_pool.frag
            shaders/screen_reed.frag
            shaders/screen_sky.frag
            shaders/screen_pull.frag
            shaders/screen_label.frag
            shaders/screen_copy.frag
            shaders/screen_spray.frag
            shaders/screen_record.frag
            shaders/screen_levels.frag
            shaders/screen_halftone.frag
            shaders/screen_colours.frag
            shaders/screen_crowd.frag
            shaders/screen_petals.frag
            shaders/screen_beads.frag
            shaders/screen_facets.frag
            shaders/screen_marbling.frag
            shaders/screen_mirrors.frag
            shaders/screen_adrift.frag
            shaders/screen_lamps.frag
            shaders/screen_swim.frag
            shaders/screen_smoke_paint.frag
            shaders/screen_blown.frag
            shaders/screen_statue_room.frag
            shaders/screen_statue.frag
            shaders/shadertoy.vert
    )
    # The particles' points read which point they are and fetch it from a
    # texture, neither of which the oldest OpenGL ES has: those two are
    # baked for the OpenGL that does instead. Where only that oldest one is
    # to be had, the particles are said not to draw and nothing else is
    # lost.
    qt_add_shaders(lw_view "lw_view_points_shaders"
        PREFIX "/lw/view"
        BASE "shaders"
        GLSL "300es,330"
        HLSL 50
        MSL 12
        FILES
            shaders/shadertoy_points.vert
            shaders/shadertoy_points.frag
            shaders/shadertoy_dots.vert
            shaders/shadertoy_dots.frag
            shaders/shadertoy_strands.vert
            shaders/shadertoy_strands.frag
            shaders/screen_billow.frag
            shaders/screen_smoke.frag
            shaders/screen_round.frag
            shaders/screen_round_shade.frag
    )

    # A Shadertoy shader is the user's own file, so it is compiled when the
    # scene asks for it rather than here, by the same compiler qsb uses.
    # Its header is in Qt's private include path, like the RHI's.
    target_link_libraries(lw_view PRIVATE Qt6::ShaderToolsPrivate)
    target_compile_definitions(lw_view PRIVATE LW_HAS_SHADER_BAKER)

    # The ones that come with the application are baked here as well, for
    # every graphics device, so that choosing one never waits on the
    # compiler. The scene takes a baked one only when its source is the
    # same as the one being drawn; anything else is still baked when asked.
    qt_add_executable(lw-shadertoy-prebake
        prebake/main.cpp
        shadertoy_source.cpp
    )
    target_include_directories(lw-shadertoy-prebake PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_link_libraries(lw-shadertoy-prebake PRIVATE Qt6::Gui Qt6::GuiPrivate Qt6::ShaderToolsPrivate)
    target_compile_definitions(lw-shadertoy-prebake PRIVATE LW_HAS_SHADER_BAKER)
    set_target_properties(lw-shadertoy-prebake PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )

    set(lw_shadertoy_sources ${lw_shadertoy_files})
    list(TRANSFORM lw_shadertoy_sources PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")
    set(lw_shadertoy_baked_dir "${CMAKE_CURRENT_BINARY_DIR}/shadertoy_baked")
    set(lw_shadertoy_baked "")
    foreach(source IN LISTS lw_shadertoy_files)
        get_filename_component(name "${source}" NAME_WE)
        list(APPEND lw_shadertoy_baked "${lw_shadertoy_baked_dir}/${name}.qsb")
    endforeach()

    add_custom_command(
        OUTPUT ${lw_shadertoy_baked}
        COMMAND "${CMAKE_COMMAND}"
                "-DQT_BIN=$<TARGET_FILE_DIR:Qt6::Core>"
                "-DTOOL=$<TARGET_FILE:lw-shadertoy-prebake>"
                "-DOUT=${lw_shadertoy_baked_dir}"
                "-DSOURCES=$<JOIN:${lw_shadertoy_sources},|>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/prebake/prebake.cmake"
        DEPENDS lw-shadertoy-prebake ${lw_shadertoy_sources} ${lw_shadertoy_parts} prebake/prebake.cmake
        COMMENT "Baking the Shadertoy shaders that come with the application"
        VERBATIM
    )

    qt_add_resources(lw_view "lw_view_shadertoy_baked"
        PREFIX "/lw/shadertoy_baked"
        BASE "${lw_shadertoy_baked_dir}"
        FILES ${lw_shadertoy_baked}
    )

    target_compile_definitions(lw_view PUBLIC LW_HAS_SHADERS)
endif()
