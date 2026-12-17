import QtQuick

// A dot: filled when on, a faint ring when off. What a lamp became once the
// window stopped being a desk.
Item {
    id: root

    property bool on: false
    property color colour: ui.accent

    implicitWidth: 6
    implicitHeight: 6

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: width / 2
        color: root.on ? root.colour : "transparent"
        border.width: root.on ? 0 : 1
        border.color: ui.ledOff

        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }
}
