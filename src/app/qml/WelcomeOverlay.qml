import QtQuick

// The first run.
//
// It asks the two questions that cannot wait and then gets out of the way
// for good. Everything else can be found later, in the window behind it.
Rectangle {
    id: root

    objectName: "welcome"

    color: ui.window

    EditorPalette { id: ui }

    // Nothing behind this is to be clicked while it is up.
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
    }

    Column {
        anchors.centerIn: parent
        width: Math.min(parent.width - ui.pad * 4, 460)
        spacing: ui.gap

        Text {
            width: parent.width

            text: qsTr("Lyrics on your wallpaper")
            wrapMode: Text.WordWrap
            color: ui.text
            font.pixelSize: 24
            font.weight: Font.DemiBold
        }

        SettingsNote {
            width: parent.width
            text: qsTr("Play something and the words appear on your desktop, in time with "
                       + "the music. Two things to decide first.")
        }

        Item {
            width: parent.width
            height: ui.gap
        }

        Column {
            width: parent.width
            spacing: 8
            visible: machine.plasmaPluginNeeded

            SettingsHeading {
                width: parent.width
                title: qsTr("Choosing the wallpaper")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("On this desktop the lyrics are a wallpaper you choose. Right-click "
                           + "the desktop, open Configure Desktop and Wallpaper, and set "
                           + "Wallpaper type to Lyrics. Your current wallpaper is kept and "
                           + "drawn underneath.")
            }
        }

        Column {
            width: parent.width
            spacing: 8
            visible: machine.autostartSupported

            SettingsHeading {
                width: parent.width
                title: qsTr("Starting with your session")
            }

            SettingsSwitch {
                width: parent.width

                label: qsTr("Start lyrics-wallpaper when I log in")
                note: qsTr("Off unless you say so. You can change it later under Settings.")
                checked: settings.startOnLogin
                onToggled: function(state) { settings.startOnLogin = state; }
            }
        }

        Item {
            width: parent.width
            height: ui.gap
        }

        EditorButton {
            anchors.right: parent.right

            label: qsTr("Done")
            primary: true
            onClicked: machine.finishFirstRun()
        }
    }
}
