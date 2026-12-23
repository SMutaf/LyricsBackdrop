import QtQuick

// One tab across the top of the controls, picking which group of them is
// shown: Text, Colours, Animation and so on. A small monospaced label, and a
// rule under the one that is open.
Item {
    id: root

    objectName: "categoryRow"

    property string label: ""
    property bool current: false

    signal clicked()

    implicitWidth: name.implicitWidth + 16
    implicitHeight: 30

    EditorPalette { id: ui }

    Text {
        id: name

        anchors.centerIn: parent
        anchors.verticalCenterOffset: -1

        text: root.label
        color: root.current || area.containsMouse ? ui.text : ui.textDim
        font.family: ui.monoFont
        font.pixelSize: 11
        font.capitalization: Font.AllUppercase
        font.letterSpacing: ui.labelSpacing
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        height: 2
        color: ui.accent
        visible: root.current
    }

    EditorPress {
        id: area

        anchors.fill: parent
        says: root.label
        current: root.current
        clear: -2
        onClicked: root.clicked()
    }
}
