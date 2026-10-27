import QtQuick

// An on and off switch. Like the slider, it reports and waits rather than
// setting itself.
Item {
    id: root

    property bool checked: false

    signal toggled(bool checked)

    implicitWidth: 40
    implicitHeight: 22

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: height / 2

        color: root.checked ? ui.accent : ui.line

        Behavior on color {
            ColorAnimation { duration: 120 }
        }
    }

    Rectangle {
        width: parent.height - 6
        height: width
        radius: width / 2
        y: 3
        x: root.checked ? parent.width - width - 3 : 3

        color: root.checked ? "#0f1117" : ui.textDim

        Behavior on x {
            NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
        }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.PointingHandCursor
        onClicked: root.toggled(!root.checked)
    }
}
