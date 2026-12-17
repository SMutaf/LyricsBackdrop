import QtQuick

// The field a value is read from: the number in the monospaced face, on a
// quiet ground, so a column of them lines up digit under digit.
Rectangle {
    id: root

    property string text: ""

    implicitWidth: Math.max(48, label.implicitWidth + 14)
    implicitHeight: 20

    radius: 3
    color: ui.lcd

    EditorPalette { id: ui }

    Text {
        id: label

        anchors.centerIn: parent
        text: root.text
        color: ui.lcdText
        font.family: ui.lcdFont
        font.pixelSize: 11
    }
}
