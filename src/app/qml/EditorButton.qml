import QtQuick

// A button, drawn rather than themed.
//
// The editor's controls are written out here instead of being taken from a
// control set and restyled. There are only a handful of them, they are all
// small, and a control that is drawn is a control that behaves the same on
// every desktop the application runs on.
Item {
    id: root

    property string label: ""

    // A filled button rather than an outlined one. One to a row at most: it
    // is what the row is for.
    property bool primary: false

    signal clicked()

    implicitWidth: text.implicitWidth + 30
    implicitHeight: 32

    opacity: enabled ? 1.0 : 0.35

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: 7

        color: {
            if (root.primary) {
                return area.pressed ? Qt.darker(ui.accent, 1.2) : ui.accent;
            }
            if (area.pressed) {
                return ui.line;
            }
            return area.containsMouse ? ui.hover : ui.raised;
        }

        border.width: root.primary ? 0 : 1
        border.color: ui.line

        Behavior on color {
            ColorAnimation { duration: 90 }
        }
    }

    Text {
        id: text

        anchors.centerIn: parent

        text: root.label
        color: root.primary ? "#0f1117" : ui.text
        font.pixelSize: ui.fontSize
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
