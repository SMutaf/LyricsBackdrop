import QtQuick

// An on and off switch, drawn as the lit push button a desk has for mute and
// solo. Like the fader, it reports and waits rather than keeping a state of
// its own.
Item {
    id: root

    property bool checked: false

    signal toggled(bool checked)

    implicitWidth: 54
    implicitHeight: 24

    EditorPalette { id: ui }

    Rectangle {
        id: button

        width: 54
        height: 24
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        radius: 4

        border.width: 1
        border.color: root.checked ? Qt.darker(ui.accent, 1.6) : "#0b0e12"

        gradient: Gradient {
            GradientStop { position: 0.0; color: root.checked ? "#4a3d1c" : (area.containsMouse ? "#323c4c" : "#2a3340") }
            GradientStop { position: 1.0; color: root.checked ? "#2f2714" : "#1b212b" }
        }

        EditorLed {
            anchors.left: parent.left
            anchors.leftMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            width: 7
            height: 7
            on: root.checked
            colour: ui.accent
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter
            text: root.checked ? "ON" : "OFF"
            color: root.checked ? ui.accent : ui.textDim
            font.pixelSize: 10
            font.bold: true
            font.letterSpacing: 1
        }

        MouseArea {
            id: area

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: root.toggled(!root.checked)
        }
    }
}
