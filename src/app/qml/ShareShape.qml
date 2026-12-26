import QtQuick

// One of the shapes a picture can have: drawn as the shape it is, with its
// name and where it is at home beside it.
Item {
    id: root

    property string shape: "square"
    property string name: ""
    property string use: ""
    property bool current: false

    signal chosen()

    implicitHeight: 56

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: ui.radius
        color: area.containsMouse && !root.current ? ui.hover : "transparent"
        border.width: root.current ? 2 : 1
        border.color: root.current ? ui.accent : ui.line
    }

    Rectangle {
        x: 28 - width / 2
        anchors.verticalCenter: parent.verticalCenter
        width: root.shape === "wide" ? 32 : root.shape === "story" ? 18 : 26
        height: root.shape === "wide" ? 18 : root.shape === "story" ? 32 : 26
        radius: 2
        color: root.current ? ui.accent : "transparent"
        border.width: root.current ? 0 : 1
        border.color: ui.textDim
    }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 58
        anchors.right: parent.right
        anchors.rightMargin: 10
        anchors.verticalCenter: parent.verticalCenter
        spacing: 2

        Text {
            text: root.name
            color: ui.text
            font.pixelSize: ui.fontSize
            font.weight: root.current ? Font.DemiBold : Font.Normal
        }

        Text {
            width: parent.width
            text: root.use
            elide: Text.ElideRight
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }
    }

    EditorPress {
        id: area

        anchors.fill: parent
        says: root.name + ", " + root.use
        choice: true
        current: root.current
        onClicked: root.chosen()
    }
}
