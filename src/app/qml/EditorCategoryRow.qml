import QtQuick

// One row of the strip down the left: a key on the desk with its lamp, lit
// for the one that is open.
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
        radius: 5

        border.width: 1
        border.color: root.current ? Qt.darker(ui.accent, 1.8) : (area.containsMouse ? ui.line : "transparent")

        gradient: Gradient {
            GradientStop { position: 0.0; color: root.current ? "#2e3442" : (area.containsMouse ? "#212834" : "transparent") }
            GradientStop { position: 1.0; color: root.current ? "#232935" : (area.containsMouse ? "#1b212b" : "transparent") }
        }
    }

    EditorLed {
        id: lamp

        anchors.left: parent.left
        anchors.leftMargin: 12
        anchors.verticalCenter: parent.verticalCenter
        width: 7
        height: 7

        on: root.current
        colour: ui.ledGreen
    }

    Column {
        anchors.left: lamp.right
        anchors.leftMargin: 12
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

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
