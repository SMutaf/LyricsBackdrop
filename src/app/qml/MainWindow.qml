import QtQuick
import QtQuick.Window

// The window. There is one.
//
// Down the left is everything there is to change, in two groups: how the
// lyrics look, and every other setting. The look sections put a large live
// preview in the middle with their controls beside it, because nothing about
// a look is a number anybody can picture without seeing it. The settings
// sections are a page of their own: there is nothing to preview about which
// player to follow.
//
// Nothing is applied on closing. Every change is in effect before the mouse
// is let go, which is why there is no save button to look for.
Item {
    id: root

    // Which section is open: the themes, one of the schema's property
    // groups, or one of the settings pages below.
    property string section: "themes"

    readonly property var settingsSections: [
        { "id": "sync", "label": qsTr("Sync") },
        { "id": "players", "label": qsTr("Players") },
        { "id": "lyrics", "label": qsTr("Lyrics sources") },
        { "id": "alerts", "label": qsTr("Notifications") },
        { "id": "screen", "label": qsTr("Screen") },
        { "id": "general", "label": qsTr("General") }
    ]

    function isCategory(id) {
        const groups = editor.categories;
        for (let index = 0; index < groups.length; ++index) {
            if (groups[index].id === id) {
                return true;
            }
        }
        return false;
    }

    // True while the section being shown is one about the look, which is
    // what decides whether there is a preview and an undo history.
    readonly property bool looking: root.section === "themes" || root.isCategory(root.section)

    // Whether anybody can actually see this. Nothing in the window moves
    // when nobody can.
    readonly property bool onScreen: Window.window !== null && Window.window.visible

    onSectionChanged: {
        if (root.isCategory(root.section)) {
            editor.category = root.section;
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
        value: root.looking && root.onScreen
    }

    // --- The bar across the top ---------------------------------------------

    Item {
        id: header

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 56

        Text {
            anchors.left: parent.left
            anchors.leftMargin: ui.pad
            anchors.verticalCenter: parent.verticalCenter

            text: root.looking ? qsTr("How the lyrics look") : qsTr("Settings")
            color: ui.text
            font.pixelSize: ui.titleFontSize
            font.weight: Font.DemiBold
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: ui.pad
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            // Only the look has a history. A setting takes effect as it is
            // made and is its own undo.
            EditorButton {
                visible: root.looking
                label: qsTr("Undo")
                enabled: editor.canUndo
                onClicked: editor.undo()
            }

            EditorButton {
                visible: root.looking
                label: qsTr("Redo")
                enabled: editor.canRedo
                onClicked: editor.redo()
            }

            EditorButton {
                visible: root.looking
                label: qsTr("Reset everything")
                enabled: !editor.isDefault
                onClicked: editor.resetAll()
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

    // --- What there is to change, down the left -----------------------------

    EditorSidebar {
        id: sidebar

        anchors.left: parent.left
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: 180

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

    // --- The look: a preview, and the controls for it ----------------------

    Item {
        id: lookArea

        objectName: "lookArea"

        anchors.left: sidebar.right
        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 1

        visible: root.looking

        // The themes are not a category of properties, so they are not a
        // list of controls either. A loader rather than two panels side by
        // side: the cards are live views, and the ones nobody is looking at
        // should not exist.
        Loader {
            id: panel

            anchors.right: parent.right
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 320

            active: root.looking
            sourceComponent: {
                if (root.section === "themes") {
                    return themePanel;
                }

                // The lyric styles are a category of properties, but the one
                // that matters is chosen from cards rather than from a row
                // of names: what a style does cannot be read off its name.
                if (root.section === "lyricStyle") {
                    return lyricStylePanel;
                }

                // So are the cards the words sit in, the album art beside
                // them: what a card looks like is seen, not named.
                if (root.section === "cards") {
                    return cardPanel;
                }

                return propertyPanel;
            }
        }

        Component {
            id: propertyPanel

            EditorPropertyPanel {}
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

        Rectangle {
            anchors.right: panel.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 1
            color: ui.line
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: panel.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            anchors.rightMargin: 1

            color: ui.panel

            EditorPreviewPane {
                anchors.fill: parent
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
        section: root.section
    }

    // The welcome the first run shows, over all of it, and gone for good
    // once its two questions are answered.
    Loader {
        anchors.fill: parent
        z: 10

        active: machine.firstRun
        sourceComponent: welcomeOverlay
    }

    Component {
        id: welcomeOverlay

        WelcomeOverlay {}
    }

    // The two that are worth having on the keyboard. Everything else in this
    // window is something to be pointed at.
    Shortcut {
        sequences: [StandardKey.Undo]
        onActivated: editor.undo()
    }

    Shortcut {
        sequences: [StandardKey.Redo]
        onActivated: editor.redo()
    }
}
