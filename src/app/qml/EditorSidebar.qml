import QtQuick
import QtQuick.Controls.Basic

// The strip down the left, like the row of section keys on a desk.
//
// Big keys for the three things that go on the wallpaper -- the words,
// a theme that moves with the music, a card -- each usable on its own or
// with the others -- and one for the screens, which cover it. Under them, the
// settings that have nothing to do with how
// anything looks, one key each.
Item {
    id: root

    // Which of them is open, or "" while a setting is.
    property string main: ""
    property string section: ""
    property var settingsSections: []

    signal chosen(string id)

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        color: ui.strip
    }

    EditorFocusFollow { view: flick }

    Flickable {
        id: flick

        anchors.fill: parent
        // The rows stop short of the edge, and the bar has that room.
        anchors.margins: 12
        anchors.rightMargin: 1

        contentWidth: width
        contentHeight: column.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: EditorScrollBar {}

        Column {
            id: column

            width: parent.width - 11
            spacing: 4

            EditorSidebarHeading {
                width: parent.width
                label: qsTr("On the wallpaper")
            }

            EditorCategoryRow {
                width: parent.width

                label: qsTr("Lyrics")
                note: qsTr("How the words are shown")
                current: root.main === "lyrics"
                onClicked: root.chosen("lyricStyle")
            }

            EditorCategoryRow {
                width: parent.width

                label: qsTr("Cards")
                note: qsTr("The words in a card")
                current: root.main === "cards"
                onClicked: root.chosen("cards")
            }

            EditorCategoryRow {
                width: parent.width

                label: qsTr("Themes")
                note: qsTr("What moves with the music")
                current: root.main === "themes"
                onClicked: root.chosen("themes")
            }

            Item {
                width: parent.width
                height: 10
            }

            EditorSidebarHeading {
                width: parent.width
                label: qsTr("Over everything")
            }

            EditorCategoryRow {
                objectName: "screensRow"
                width: parent.width

                label: qsTr("Screens")
                note: qsTr("The song on the whole display")
                current: root.main === "screens"
                onClicked: root.chosen("screens")
            }

            Item {
                width: parent.width
                height: 10
            }

            EditorSidebarHeading {
                width: parent.width
                label: qsTr("Settings")
            }

            Repeater {
                model: root.settingsSections

                delegate: EditorCategoryRow {
                    id: page

                    required property var modelData

                    width: parent.width

                    label: page.modelData.label
                    current: root.section === page.modelData.id
                    onClicked: root.chosen(page.modelData.id)
                }
            }
        }
    }
}
