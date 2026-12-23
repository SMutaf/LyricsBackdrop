import QtQuick

// One row of the strip down the left, with a short rule in the ink beside
// the one that is open.
Item {
    id: root

    objectName: "categoryRow"

    property string label: ""
    property bool current: false

    // A line under the name, for the big keys that open a whole section.
    property string note: ""

    signal clicked()

    height: root.note === "" ? 36 : 52

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: ui.radius
        color: root.current ? ui.selected : (area.containsMouse ? ui.hover : "transparent")
    }

    Rectangle {
        id: lamp

        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        width: 2
        height: parent.height - 18
        radius: 1
        color: ui.accent
        visible: root.current
    }

    Column {
        anchors.left: lamp.right
        anchors.leftMargin: 10
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            width: parent.width

            text: root.label
            elide: Text.ElideRight
            color: root.current ? ui.text : ui.textDim
            font.pixelSize: root.note === "" ? ui.fontSize : 14
            font.weight: root.note === "" ? Font.Normal : Font.DemiBold
        }

        Text {
            width: parent.width
            visible: root.note !== ""

            text: root.note
            elide: Text.ElideRight
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }
    }

    EditorPress {
        id: area

        anchors.fill: parent
        says: root.note === "" ? root.label : root.label + ", " + root.note
        current: root.current
        clear: -2
        onClicked: root.clicked()
    }
}
