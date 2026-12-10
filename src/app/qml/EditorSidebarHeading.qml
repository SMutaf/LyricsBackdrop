import QtQuick

// The name of a group of keys down the left, silk-screened with a rule
// beside it, the way a desk marks off its sections.
Item {
    id: root

    property string label: ""

    height: 34

    EditorPalette { id: ui }

    Text {
        id: name

        anchors.left: parent.left
        anchors.leftMargin: 4
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 8

        text: root.label
        color: ui.textDim
        font.pixelSize: 10
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 2
        font.weight: Font.DemiBold
    }

    Rectangle {
        anchors.left: name.right
        anchors.leftMargin: 8
        anchors.right: parent.right
        anchors.verticalCenter: name.verticalCenter
        height: 1
        color: ui.line
    }
}
