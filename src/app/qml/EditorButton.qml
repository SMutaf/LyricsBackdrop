import QtQuick

// A button, drawn as the square keys on a desk: dark and raised, or for the
// one a row is for, amber.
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
        radius: 4

        border.width: 1
        border.color: root.primary ? Qt.darker(ui.accent, 1.5) : "#0b0e12"

        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: root.primary ? (area.pressed ? "#e0a52a" : "#ffd36b")
                                    : (area.pressed ? "#1b212b" : (area.containsMouse ? "#344052" : "#2a3340"))
            }
            GradientStop {
                position: 1.0
                color: root.primary ? (area.pressed ? "#c98f1c" : ui.accent)
                                    : (area.pressed ? "#222a36" : "#1c222c")
            }
        }
    }

    Text {
        id: text

        anchors.centerIn: parent

        text: root.label
        color: root.primary ? "#1a1406" : ui.text
        font.pixelSize: 12
        font.weight: Font.DemiBold
        font.letterSpacing: 0.5
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
