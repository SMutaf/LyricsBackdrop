import QtQuick

// The name of a group in the list down the left, with the room around it
// that tells the eye the rows under it belong together.
Item {
    id: root

    property string label: ""

    height: 38

    EditorPalette { id: ui }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 6

        text: root.label
        color: ui.textDim
        font.pixelSize: ui.smallFontSize
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 1
    }
}
