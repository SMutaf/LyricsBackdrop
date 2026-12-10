import QtQuick

// A small display a value is read from, in green on black like the readouts
// on a desk.
Rectangle {
    id: root

    property string text: ""

    implicitWidth: Math.max(48, label.implicitWidth + 14)
    implicitHeight: 20

    radius: 3
    color: ui.lcd
    border.width: 1
    border.color: "#000000"

    EditorPalette { id: ui }

    Text {
        id: label

        anchors.centerIn: parent
        text: root.text
        color: ui.lcdText
        font.family: ui.lcdFont
        font.pixelSize: 12
    }
}
