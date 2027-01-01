import QtQuick
import QtQuick.Window

// The window. There is one.
//
// Laid out like a desk. Down the left, the three things that go on the
// wallpaper -- the words, a theme, a card -- and under them the settings.
// In the middle, the monitor: a large live preview, and under it a rack of
// whatever can be picked for the section open. On the right, the mixer: the
// controls for it, a group at a time, with what few people need last.
//
// Nothing is applied on closing. Every change is in effect before the mouse
// is let go, which is why there is no save button to look for.
Item {
    id: root

    // Which section is open: "lyricStyle", "themes" or "cards" for the three
    // things on the wallpaper, "screens" for the full-screen ones, one of the
    // schema's groups for a set of controls on the mixer, or one of the
    // settings pages.
    property string section: "themes"

    // Which of the three is on the monitor, whatever group the mixer shows.
    property string main: "themes"

    readonly property var settingsSections: [
        { "id": "sync", "label": qsTr("Sync") },
        { "id": "players", "label": qsTr("Players") },
        { "id": "alerts", "label": qsTr("Notifications") },
        { "id": "screen", "label": qsTr("Display") },
        { "id": "general", "label": qsTr("General") },
        { "id": "about", "label": qsTr("About") }
    ]

    // The groups each of the three puts on the mixer, in order. Advanced is
    // always last: it is there for the few who want it.
    // How far the rack and the settings have come in after a move between
    // the themes, the words and the cards: from a little below, fading up.
    property real arrival: 1.0

    NumberAnimation {
        id: arriving

        target: root
        property: "arrival"
        from: 0.0
        to: 1.0
        duration: 280
        easing.type: Easing.OutCubic
    }

    onMainChanged: {
        root.scopeToMain();
        arriving.restart();
    }

    // The settings shown are those of the thing in hand: the words' while
    // it is the words or their card, the scene's while it is the theme.
    function scopeToMain() {
        editor.scope = root.main === "themes" ? "scene" : "words";
    }

    // Pressed on the preview: "words" or "scene". Its own section opens,
    // unless it is the one open already.
    function pick(thing) {
        const wanted = thing === "scene" ? "themes" : (editor.hasCard ? "cards" : "lyrics");
        if (root.main !== wanted) {
            root.section = wanted === "lyrics" ? "lyricStyle" : wanted;
        }
    }

    // The lyrics, the card or the theme taken off the wallpaper, as one step to undo. The
    // words in a card are the card's, and go with it.
    function deleteThing(thing) {
        if (thing === "scene") {
            themes.chooseNone();
        } else {
            editor.setValue("lyrics", editor.hasCard ? "cardStyle" : "lyricStyle", "none");
        }
    }

    // What the open section is about, which is also what was pressed on the preview last:
    // a press there opens its section.
    function deleteChosen() {
        if (!root.somethingChosen) {
            return;
        }
        if (root.main === "themes") {
            themes.chooseNone();
        } else {
            editor.setValue("lyrics", root.main === "cards" ? "cardStyle" : "lyricStyle", "none");
        }
    }

    readonly property var mixerGroups: ({
        "lyrics": ["lyricStyle", "text", "colors", "animation", "layout", "position"],
        "themes": ["place", "shape", "colors", "animation", "advanced"],
        "cards": ["cards", "animation", "position"]
    })

    function isCategory(id) {
        const groups = editor.categories;
        for (let index = 0; index < groups.length; ++index) {
            if (groups[index].id === id) {
                return true;
            }
        }
        return false;
    }

    // The groups on the mixer just now: the ones the open section puts there
    // that this document has anything in.
    // Whether the open section has a thing chosen to change: no card, no
    // theme's scene, or no words at all leave nothing for the settings.
    readonly property bool somethingChosen: root.main === "cards" ? editor.hasCard
                                          : root.main === "themes" ? editor.hasScene
                                          : root.main === "lyrics" ? editor.hasLyricStyle
                                          : true

    readonly property var tabs: {
        if (!root.somethingChosen) {
            return [];
        }
        const wanted = root.mixerGroups[root.main] || [];
        const groups = editor.shownCategories;
        const shown = [];
        for (let w = 0; w < wanted.length; ++w) {
            for (let g = 0; g < groups.length; ++g) {
                if (groups[g].id === wanted[w]) {
                    shown.push(groups[g]);
                }
            }
        }
        return shown;
    }

    // True while the section being shown is one about the look, which is
    // what decides whether there is a preview and an undo history.
    readonly property bool looking: root.section === "themes" || root.section === "cards"
                                    || root.section === "screens"
                                    || root.isCategory(root.section)

    // Whether anybody can actually see this. Nothing in the window moves
    // when nobody can.
    // Put away in the taskbar counts as not seen: the window is still
    // "visible" to Qt then.
    readonly property bool onScreen: Window.window !== null && Window.window.visible
                                     && Window.visibility !== Window.Minimized

    // A full screen is on: nothing under it needs to move.
    readonly property bool covered: typeof screenShow !== "undefined" && screenShow !== null && screenShow.open
    readonly property bool onScreens: root.main === "screens"

    // The welcome is over everything: Tab is not to go behind it.
    readonly property bool welcoming: machine.firstRun

    // The open group is one of the mixer's, but the look just chosen has
    // nothing in it, as when a theme is taken away with its Shape open. There
    // would be nothing to show of it, so the section it was in opens instead.
    readonly property bool groupGone: (root.mixerGroups[root.main] || []).indexOf(root.section) >= 0
                                      && !root.isCategory(root.section) && root.section !== root.main

    // Not at once: the section is what groupGone is worked out from.
    onGroupGoneChanged: Qt.callLater(root.leaveGoneGroup)

    function leaveGoneGroup() {
        if (root.groupGone) {
            root.section = root.main === "lyrics" ? "lyricStyle" : root.main;
        }
    }

    function firstTab() {
        return root.tabs.length > 0 ? root.tabs[0].id : "";
    }

    onSectionChanged: {
        if (root.section === "themes") {
            root.main = "themes";
        } else if (root.section === "cards") {
            root.main = "cards";
        } else if (root.section === "lyricStyle") {
            root.main = "lyrics";
        } else if (root.section === "screens") {
            // Nothing of the wallpaper's look is changed there.
            root.main = "screens";
            return;
        } else if (root.isCategory(root.section)) {
            // A group: on the mixer of whichever of the three has it,
            // the one open if it does.
            const here = root.mixerGroups[root.main] || [];
            if (here.indexOf(root.section) < 0) {
                for (const each of ["lyrics", "themes", "cards"]) {
                    if (root.mixerGroups[each].indexOf(root.section) >= 0) {
                        root.main = each;
                        break;
                    }
                }
            }
            editor.category = root.section;
            if (mixerPanel.item !== null) {
                mixerPanel.item.reveal(root.section);
            }
            return;
        } else {
            return;
        }

        // One of the three: its first group on the mixer.
        const first = root.firstTab();
        if (first !== "") {
            editor.category = first;
        }
    }

    Component.onCompleted: {
        root.scopeToMain();
        const first = root.firstTab();
        if (first !== "") {
            editor.category = first;
        }
    }

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        color: ui.window
    }

    // The placeholder song loops only while somebody is watching it: the
    // window open, and a section that has a preview in it.
    Binding {
        target: preview
        property: "running"
        value: root.looking && root.onScreen && !root.covered
    }

    // --- The bar across the top ---------------------------------------------

    Rectangle {
        id: header

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 58

        color: ui.window
        enabled: !root.welcoming

        Row {
            anchors.left: parent.left
            anchors.leftMargin: ui.pad
            anchors.verticalCenter: parent.verticalCenter
            spacing: 14

            Column {
                anchors.verticalCenter: parent.verticalCenter
                spacing: 3

                Text {
                    text: "LyricsBackdrop"
                    color: ui.text
                    font.family: ui.monoFont
                    font.pixelSize: 14
                    font.letterSpacing: 1.5
                }

                Text {
                    text: !root.looking ? qsTr("Settings") : root.onScreens ? qsTr("Screens") : editor.styleName
                    color: ui.textDim
                    font.pixelSize: ui.smallFontSize
                }
            }
        }

        // What the preview is hearing: the placeholder song's levels, beat
        // and tempo, moving while the preview plays it.
        EditorMeter {
            anchors.verticalCenter: parent.verticalCenter
            // Beside the name, the way the desk had it.
            x: 250

            segments: 16
            visible: root.looking && headerActions.x - x - width > 16

            live: root.looking && root.onScreen && preview.rhythm.active
            levelLeft: Math.min(1, preview.rhythm.bass * 1.1)
            levelRight: Math.min(1, (preview.rhythm.mid + preview.rhythm.treble) * 0.7)
            beat: preview.rhythm.beatStrength
            tempo: preview.rhythm.tempoBpm
        }

        Row {
            id: headerActions

            anchors.right: parent.right
            anchors.rightMargin: ui.pad
            anchors.verticalCenter: parent.verticalCenter
            spacing: 6

            EditorModeSwitch {
                anchors.verticalCenter: parent.verticalCenter
            }

            Item {
                width: 6
                height: 1
            }

            // A picture of what is really playing, in the look in use.
            EditorButton {
                objectName: "shareButton"
                visible: root.looking
                anchors.verticalCenter: parent.verticalCenter
                label: qsTr("Share a picture")
                onClicked: root.onScreens ? share.showScreen() : share.show()
            }

            Item {
                width: 6
                height: 1
            }

            // Only the look has a history. A setting takes effect as it is
            // made and is its own undo.
            EditorHistoryButton {
                visible: root.looking && !root.onScreens
                anchors.verticalCenter: parent.verticalCenter
                tip: qsTr("Undo (Ctrl+Z)")
                enabled: editor.canUndo
                onClicked: editor.undo()
            }

            EditorHistoryButton {
                visible: root.looking && !root.onScreens
                anchors.verticalCenter: parent.verticalCenter
                forward: true
                tip: qsTr("Redo (Ctrl+Y)")
                enabled: editor.canRedo
                onClicked: editor.redo()
            }

            EditorButton {
                // Everything about the one thing being looked at, and
                // nothing about the rest.
                objectName: "resetChosen"
                visible: root.looking && !root.onScreens
                label: root.main === "themes" ? qsTr("Reset theme")
                       : root.main === "cards" ? qsTr("Reset card") : qsTr("Reset lyrics")
                enabled: root.main === "themes" ? themes.currentEdited
                         : root.somethingChosen && !editor.wordsAreDefault
                onClicked: {
                    if (root.main === "themes") {
                        themes.restoreCurrent();
                    } else {
                        editor.resetWords();
                    }
                }
            }

            Item {
                width: 6
                height: 1
            }

            EditorButton {
                label: qsTr("Done")
                primary: true
                onClicked: Window.window.close()
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: ui.line
        }
    }

    // --- What there is, down the left ---------------------------------------

    EditorSidebar {
        id: sidebar

        anchors.left: parent.left
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: 210

        enabled: !root.welcoming

        main: root.looking ? root.main : ""
        section: root.section
        settingsSections: root.settingsSections

        onChosen: function(id) { root.section = id; }
    }

    Rectangle {
        anchors.left: sidebar.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: 1
        color: ui.line
    }

    // --- The look: the monitor and its rack, and the mixer -----------------

    Item {
        id: lookArea

        objectName: "lookArea"

        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 1

        visible: root.looking
        enabled: !root.welcoming

        // --- the mixer, on the right ---

        Rectangle {
            id: mixer

            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 350

            color: ui.panel

            EditorSidebarHeading {
                id: mixerHeading

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: ui.pad
                anchors.rightMargin: ui.pad

                label: root.onScreens ? qsTr("Full screen") : qsTr("Mixer")
            }

            Flow {
                id: tabRow

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: mixerHeading.bottom
                anchors.leftMargin: ui.pad
                anchors.rightMargin: ui.pad
                anchors.topMargin: 4

                spacing: 5

                Repeater {
                    model: root.tabs

                    delegate: EditorMixerTab {
                        required property var modelData

                        label: modelData.id === "lyricStyle" ? qsTr("Basics")
                                                             : (modelData.id === "cards" ? qsTr("Card")
                                                                                         : modelData.label)
                        // Lit for the section at the top of the column: the
                        // names are a way along it now, not doors.
                        current: root.looking && mixerPanel.item !== null
                                 && mixerPanel.item.topGroup === modelData.id
                        onClicked: {
                            root.section = modelData.id;
                            if (mixerPanel.item !== null) {
                                mixerPanel.item.reveal(modelData.id);
                            }
                        }
                    }
                }
            }

            Rectangle {
                id: tabRule

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: tabRow.bottom
                anchors.topMargin: root.onScreens ? 0 : 12
                height: 1
                color: ui.line
            }

            Loader {
                id: mixerPanel

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: tabRule.bottom
                anchors.bottom: parent.bottom

                active: root.looking
                sourceComponent: root.onScreens ? screenMixer : propertyPanel
                opacity: root.arrival
                transform: Translate { y: (1.0 - root.arrival) * 10 }
            }
        }

        Rectangle {
            anchors.right: mixer.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            color: ui.line
        }

        // --- the monitor, and the rack under it ---

        Item {
            id: centre

            anchors.left: parent.left
            anchors.right: mixer.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.rightMargin: 1

            // One room for what is on show: the preview and, under it,
            // what can be picked, on the same darker ground with nothing
            // drawn between them.
            Rectangle {
                anchors.fill: parent
                color: ui.stage
            }

            Item {
                id: monitor

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: Math.round(parent.height * 0.52)

                EditorPreviewPane {
                    anchors.fill: parent
                    visible: !root.onScreens

                    // How the things in the preview show they can be taken
                    // hold of: the words' frame for the words, the card's
                    // outline for a card, the scene's things on a theme.
                    mode: root.main
                    onPicked: function(thing) { root.pick(thing); }
                    onDeleted: function(thing) { root.deleteThing(thing); }
                }

                // The screens have a preview of their own, made when they
                // are first looked at.
                Loader {
                    anchors.fill: parent
                    active: root.onScreens
                    sourceComponent: screenPreview
                }
            }

            Item {
                id: rack

                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: monitor.bottom
                anchors.bottom: parent.bottom

                Row {
                    id: rackHeading

                    anchors.left: parent.left
                    anchors.leftMargin: ui.pad + 4
                    anchors.top: parent.top
                    anchors.topMargin: 8
                    height: 26
                    spacing: 10

                    Text {
                        anchors.baseline: parent.bottom
                        anchors.baselineOffset: -8
                        text: root.main === "themes" ? qsTr("Themes")
                                                     : root.main === "cards" ? qsTr("Cards")
                                                     : root.onScreens ? qsTr("Screens")
                                                                      : qsTr("Lyric styles")
                        color: ui.text
                        font.pixelSize: ui.fontSize
                        font.weight: Font.DemiBold
                    }

                    Text {
                        anchors.baseline: parent.bottom
                        anchors.baselineOffset: -8
                        text: qsTr("Hover over one to see it move")
                        color: ui.textDim
                        font.pixelSize: ui.smallFontSize
                    }
                }

                // Having none of them is a button rather than one more
                // picture: there would be nothing on it.
                EditorButton {
                    objectName: "chooseNone"

                    anchors.right: parent.right
                    anchors.rightMargin: ui.pad + 4
                    anchors.verticalCenter: rackHeading.verticalCenter

                    visible: !root.onScreens
                    enabled: root.somethingChosen
                    label: root.main === "themes" ? qsTr("No theme")
                                                  : root.main === "cards" ? qsTr("No card")
                                                                          : qsTr("No lyrics")
                    onClicked: root.deleteChosen()
                }

                // The cards are live views, and the ones nobody is looking
                // at should not exist, so one rack at a time.
                Loader {
                    id: panel

                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: rackHeading.bottom
                    anchors.bottom: parent.bottom
                    anchors.leftMargin: 4

                    active: root.looking
                    opacity: root.arrival
                    transform: Translate { y: (1.0 - root.arrival) * 16 }
                    sourceComponent: {
                        if (root.main === "themes") {
                            return themePanel;
                        }
                        if (root.main === "cards") {
                            return cardPanel;
                        }
                        if (root.onScreens) {
                            return screenPanel;
                        }
                        return lyricStylePanel;
                    }
                }
            }
        }

        Component {
            id: propertyPanel

            EditorPropertyPanel {
                groups: root.tabs
                emptyText: root.main === "cards" ? qsTr("Choose a card to change it")
                         : root.main === "themes" ? qsTr("Choose a theme to change it")
                         : root.main === "lyrics" ? qsTr("Choose a lyric style to change it")
                         : qsTr("Nothing to change here")
            }
        }

        Component {
            id: screenMixer

            EditorScreenMixer {}
        }

        Component {
            id: screenPreview

            EditorScreenPreview { live: root.onScreen && !root.covered }
        }

        Component {
            id: screenPanel

            EditorScreenPanel { live: root.onScreen && !root.covered }
        }

        Component {
            id: themePanel

            EditorThemePanel {}
        }

        Component {
            id: lyricStylePanel

            EditorLyricStylePanel {}
        }

        Component {
            id: cardPanel

            EditorLyricStylePanel {
                objectName: "cardPanel"

                key: "cardStyle"
                styles: cardStyles
                heading: qsTr("Card")
            }
        }
    }

    // --- Everything else ----------------------------------------------------

    SettingsPane {
        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 1

        visible: !root.looking
        enabled: !root.welcoming
        section: root.section
    }

    // The welcome the first run shows, over all of it, and gone for good
    // once its two questions are answered.
    Loader {
        anchors.fill: parent
        z: 10

        active: root.welcoming
        sourceComponent: welcomeOverlay
    }

    Component {
        id: welcomeOverlay

        WelcomeOverlay {}
    }

    // The ones that are worth having on the keyboard, while what they change
    // is in sight: not on a page of settings, nor on the screens.
    readonly property bool undoing: root.looking && !root.onScreens && !root.welcoming

    Shortcut {
        enabled: root.undoing
        sequences: [StandardKey.Undo]
        onActivated: editor.undo()
    }

    Shortcut {
        enabled: root.undoing
        sequences: [StandardKey.Redo]
        onActivated: editor.redo()
    }

    // A field being written in keeps the key for itself.
    Shortcut {
        enabled: root.undoing
        sequences: [StandardKey.Delete]
        onActivated: root.deleteChosen()
    }
}
