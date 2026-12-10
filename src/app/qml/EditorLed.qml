import QtQuick

// A lamp, the kind a desk has above every button: dark when off, and when on
// a bright dot with a little light around it.
Item {
    id: root

    property bool on: false
    property color colour: "#3dff7a"

    implicitWidth: 8
    implicitHeight: 8

    EditorPalette { id: ui }

    Rectangle {
        anchors.centerIn: parent
        width: parent.width * 2.2
        height: width
        radius: width / 2
        color: root.colour
        opacity: root.on ? 0.22 : 0.0

        Behavior on opacity {
            NumberAnimation { duration: 120 }
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: root.on ? root.colour : ui.ledOff
        border.width: 1
        border.color: root.on ? Qt.lighter(root.colour, 1.3) : "#0b0e12"

        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }
}
