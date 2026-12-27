# Composition root: the only place that creates modules and wires them
# together. It also owns the tray icon, the settings window and the settings
# themselves.
#
# Built as a library with a thin executable on top, so that the parts worth
# testing on their own, settings above all, can be.
lw_add_module(app
    SOURCES
        desktop_icon_model.h
        desktop_icon_model.cpp
        settings.h
        settings.cpp
        settings_page.h
        settings_page.cpp
        style_property_model.h
        style_property_model.cpp
        style_editor.h
        style_editor.cpp
        style_preview.h
        style_preview.cpp
        main_window.h
        main_window.cpp
        theme_library.h
        theme_library.cpp
        theme_model.h
        theme_model.cpp
        lyric_style_model.h
        lyric_style_model.cpp
        artwork_file.h
        artwork_file.cpp
        single_instance.h
        single_instance.cpp
        update_check.h
        update_check.cpp
        logging.h
        logging.cpp
        app_icon.h
        app_icon.cpp
        tray_icon.h
        tray_icon.cpp
        tray_notification_sink.h
        tray_notification_sink.cpp
        chosen_key.h
        chosen_key.cpp
        screen_window.h
        screen_window.cpp
        share_moment.h
        share_moment.cpp
        picture_maker.h
        picture_maker.cpp
        share_picture.h
        share_picture.cpp
        share_window.h
        share_window.cpp
        desktop_view.h
        desktop_view.cpp
        application.h
        application.cpp
    PUBLIC_LIBS
        Qt6::Core
        Qt6::Gui
        Qt6::Quick
        Qt6::Widgets
        lw::artwork
        lw::audio
        lw::classifier
        lw::core
        lw::lyrics
        lw::notifications
        lw::platform
        lw::state
        lw::style
        lw::view
)

# A picture to be shared is drawn out of sight and read back off the graphics
# device, whose header is in Qt's private include path. See src/view.
target_link_libraries(lw_app PRIVATE Qt6::GuiPrivate)

target_compile_definitions(lw_app PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

qt_add_resources(lw_app "lw_app_qml"
    PREFIX "/lw/app"
    BASE "qml"
    FILES
        qml/MainWindow.qml
        qml/WelcomeOverlay.qml
        qml/EditorPalette.qml
        qml/EditorScrollBar.qml
        qml/EditorHistoryButton.qml
        qml/EditorModeSwitch.qml
        qml/EditorLcd.qml
        qml/EditorMeter.qml
        qml/EditorMixerTab.qml
        qml/EditorPress.qml
        qml/EditorFocusFollow.qml
        qml/EditorButton.qml
        qml/EditorSlider.qml
        qml/EditorToggle.qml
        qml/EditorChoice.qml
        qml/EditorAnchorGrid.qml
        qml/EditorAlignment.qml
        qml/EditorFontField.qml
        qml/EditorColorField.qml
        qml/EditorColourSets.qml
        qml/EditorTextField.qml
        qml/EditorPropertyRow.qml
        qml/EditorPropertyPanel.qml
        qml/EditorPropertySection.qml
        qml/EditorCategoryRow.qml
        qml/EditorSidebar.qml
        qml/EditorSidebarHeading.qml
        qml/SettingsPane.qml
        qml/SettingsHeading.qml
        qml/SettingsNote.qml
        qml/SettingsSwitch.qml
        qml/EditorThemeCard.qml
        qml/picture_turns.js
        qml/EditorThemePanel.qml
        qml/EditorLyricStyleCard.qml
        qml/EditorLyricStylePanel.qml
        qml/EditorPreviewPane.qml
        qml/EditorPictureChoice.qml
        qml/EditorKeyField.qml
        qml/EditorScreenCard.qml
        qml/EditorWordMark.qml
        qml/EditorScreenPanel.qml
        qml/EditorScreenMixer.qml
        qml/EditorScreenPreview.qml
        qml/ScreenShow.qml
        qml/ShareWindow.qml
        qml/ShareShape.qml
        qml/screen_sample.js
        qml/PreviewIcons.qml
        qml/PreviewBoxHandles.qml
        qml/PreviewKnob.qml
        qml/PreviewRecordHandles.qml
        qml/PreviewStackingMenu.qml
)

# The gallery's pictures, made ahead of time by tools/make_gallery_pictures.ps1
# so that opening the themes or the cards draws nothing: each card shows its
# picture at once, and only the one under the mouse is drawn live.
file(GLOB_RECURSE lw_gallery_pictures RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/previews/*.jpg")
qt_add_resources(lw_app "lw_app_gallery_pictures"
    PREFIX "/lw/app"
    FILES ${lw_gallery_pictures}
)

# Whose work is in here, for the About page: read in the window, so that it is
# there wherever the program has been put.
qt_add_resources(lw_app "lw_app_notices"
    PREFIX "/lw/app"
    BASE "${PROJECT_SOURCE_DIR}"
    FILES "${PROJECT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
)

# WIN32 so that starting it does not flash a console window: everything it
# has to say goes to the log file and the tray.
qt_add_executable(lyricsbackdrop WIN32
    main.cpp
)

# The icon the program itself carries, which is what the taskbar, the Start
# menu and the file manager show. Made by the icon-maker tool.
# The version beside it is what the file's properties show, and what the
# installer reads to know which version it is putting in place.
if(WIN32)
    set(lw_resources "${CMAKE_CURRENT_BINARY_DIR}/lyricsbackdrop.rc")
    configure_file(lyricsbackdrop.rc.in "${lw_resources}" @ONLY)
    target_sources(lyricsbackdrop PRIVATE "${lw_resources}")
    # Said here because the resource compiler does not say what it read: the
    # program would keep the old icon when a new one is written.
    set_source_files_properties("${lw_resources}" PROPERTIES
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/icon/lyricsbackdrop.ico"
    )
endif()

target_compile_definitions(lyricsbackdrop PRIVATE
    LW_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(lyricsbackdrop PRIVATE
    Qt6::Widgets
    Qt6::QuickControls2
    lw::app
    lw::warnings
    lw::sanitizers
)

set_target_properties(lyricsbackdrop PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
