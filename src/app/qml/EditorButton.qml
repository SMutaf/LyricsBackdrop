import QtQuick

// A button: a thin outline, or for the one a row is for, filled with the ink.
Item {
    id: root

    property string label: ""

    // Filled rather than plain. One to a row at most: it is what the row is
    // for.
    property bool primary: false

    signal clicked()

    implicitWidth: text.implicitWidth + 28
    implicitHeight: 30

    opacity: enabled ? 1.0 : 0.35

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: ui.radius

        color: root.primary ? (area.pressed ? Qt.darker(ui.accent, 1.2) : ui.accent)
                            : (area.pressed ? ui.selected : (area.containsMouse ? ui.hover : "transparent"))

        border.width: root.primary ? 0 : 1
        border.color: ui.line
    }

    Text {
        id: text

        anchors.centerIn: parent

        text: root.label
        color: root.primary ? ui.inkOnAccent : ui.text
        font.pixelSize: 12
        font.weight: root.primary ? Font.DemiBold : Font.Normal
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
