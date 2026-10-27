import QtQuick

// The name of a block of settings, with the rule under it.
//
// The same heading the property panel uses, so that a settings page and a
// panel of controls read as two parts of one window rather than as two
// windows that happen to be open.
Item {
    id: root

    property string title: ""

    height: 30

    EditorPalette { id: ui }

    Text {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 8

        text: root.title
        color: ui.textDim
        font.pixelSize: ui.smallFontSize
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 1
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 2
        height: 1
        color: ui.line
    }
}
