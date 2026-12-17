import QtQuick

// The name of a group, in small spaced capitals in the monospaced face.
Item {
    id: root

    property string label: ""

    height: 34

    EditorPalette { id: ui }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: 4
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 8

        text: root.label
        color: ui.textDim
        font.family: ui.monoFont
        font.pixelSize: 10
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 2
    }
}
