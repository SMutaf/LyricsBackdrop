import QtQuick
import QtQuick.Controls.Basic

import "../view/screens/screens.js" as Screens

// What there is to a screen besides which one: opening it, the colours of the ones
// that have a choice of them, and the key that opens it from anywhere.
Item {
    id: root

    objectName: "screenMixer"

    // The property panel is asked for these by whatever drives the mixer.
    readonly property string topGroup: ""
    function reveal(group) {}

    readonly property var look: Screens.all[Screens.indexOf(settings.screenLook)]
    // The one whose colours can be chosen, or none.
    readonly property string coloured: root.look.options !== undefined ? root.look.id : ""
    readonly property var options: Screens.optionsOf(root.look, settings.screenOptions)

    EditorPalette { id: ui }

    // One of the two colours, under what it is the colour of.
    component ColourLine: Column {
        id: colour

        property string label: ""
        property string part: ""

        width: parent.width
        spacing: 6

        Text {
            text: colour.label
            color: ui.text
            font.pixelSize: ui.fontSize
        }

        EditorColorField {
            objectName: "screenColour-" + colour.part
            width: parent.width
            // Strong ones, since each of them may have to fill the display.
            swatches: ["#ffffff", "#111111", "#e2000f", "#ff6a13", "#ffd21f", "#0a8f4e", "#1747e0", "#ff9ec4"]
            value: root.options[colour.part] || "#ffffff"
            onPicked: function(chosen) { settings.setScreenOption(root.coloured, colour.part, chosen); }
        }
    }

    component KeyLine: Item {
        id: line

        property string keys: ""
        property string does: ""

        width: parent.width
        height: 26

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: line.does
            color: ui.text
            font.pixelSize: ui.fontSize
        }

        Text {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: line.keys
            color: ui.textDim
            font.pixelSize: ui.fontSize
        }
    }

    Flickable {
        id: list

        anchors.fill: parent

        contentWidth: width
        contentHeight: column.height + 2 * ui.pad
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: EditorScrollBar {}

        Column {
            id: column

            x: ui.pad
            y: ui.pad
            width: list.width - 2 * ui.pad
            spacing: 12

            EditorButton {
                objectName: "showScreen"
                width: parent.width
                height: 38
                label: qsTr("Show full screen")
                primary: true
                onClicked: screenShow.show()
            }

            SettingsNote {
                width: parent.width
                bottomPadding: 10
                text: qsTr("Covers the whole display with the screen chosen here. The wallpaper rests until it is closed.")
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Colour")
                visible: root.coloured !== ""
            }

            // Made anew for each screen, so that a colour of one's own is open to
            // be seen on the one it was chosen for.
            Repeater {
                model: root.coloured !== "" ? [root.coloured] : []

                delegate: Column {
                    objectName: "screenColours"
                    width: column.width
                    spacing: 12

                    ColourLine { label: qsTr("Lyrics"); part: "lyrics" }
                    ColourLine { label: qsTr("Background"); part: "background" }

                    SettingsSwitch {
                        objectName: "screenSwap"
                        width: parent.width
                        label: qsTr("Swap them with every line")
                        checked: root.options.swap === true
                        onToggled: function(on) { settings.setScreenOption(root.coloured, "swap", on); }
                    }

                    EditorButton {
                        objectName: "resetScreenColours"
                        label: qsTr("Back to red and white")
                        enabled: settings.screenOptions[root.coloured] !== undefined
                        onClicked: settings.resetScreenOptions(root.coloured)
                    }

                    Item { width: 1; height: 1 }
                }
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Key")
                visible: screenShow.hasKeys
            }

            EditorKeyField {
                id: key

                width: parent.width
                visible: screenShow.hasKeys
                value: settings.screenKey
                onChoosingChanged: screenShow.choosingKey = choosing
                onChosen: function(value) { settings.screenKey = value; }
            }

            SettingsNote {
                objectName: "keyNote"
                width: parent.width
                bottomPadding: 10
                visible: screenShow.hasKeys
                color: key.refused || (settings.screenKey !== "" && !screenShow.keyWorks && !key.choosing) ? ui.ledRed : ui.textDim
                text: key.refused ? qsTr("Pick a function key, or hold Ctrl or Alt with another one.")
                    : settings.screenKey !== "" && !screenShow.keyWorks && !key.choosing
                      ? qsTr("Another application already uses this key. Choose a different one.")
                      : qsTr("Opens and closes the full screen from any window.")
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("While it is open")
            }

            Column {
                width: parent.width

                KeyLine { does: qsTr("Another screen"); keys: qsTr("Left and right arrows") }
                KeyLine { does: qsTr("Close"); keys: qsTr("Esc or double click") }
            }
        }
    }
}
