import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Shapes

// Undo or redo as the curved arrow spreadsheets use, with the word in a tip:
// the arrow is recognised at a glance where the word has to be read.
Item {
    id: root

    // Back a step, or forward again: the same arrow, turned the other way.
    property bool forward: false
    property string tip: ""

    signal clicked()

    implicitWidth: 30
    implicitHeight: 30

    opacity: enabled ? 1.0 : 0.35

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: ui.radius

        color: area.pressed ? ui.selected : (area.containsMouse ? ui.hover : "transparent")
        border.width: 1
        border.color: ui.line
    }

    Shape {
        anchors.centerIn: parent
        width: 16
        height: 16

        // Drawn as undo; redo is the same arrow seen in a mirror.
        transform: Scale {
            origin.x: 8
            xScale: root.forward ? -1 : 1
        }

        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: ui.text
            strokeWidth: 1.6
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            // The tail, curving round from below on the right.
            startX: 12.5
            startY: 13
            PathQuad { x: 4; y: 6; controlX: 14.5; controlY: 6 }
        }

        ShapePath {
            strokeColor: ui.text
            strokeWidth: 1.6
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin

            // The head, pointing back.
            startX: 7.2
            startY: 2.6
            PathLine { x: 3.6; y: 6 }
            PathLine { x: 7.2; y: 9.4 }
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }

    ToolTip.visible: area.containsMouse && root.tip !== ""
    ToolTip.delay: 500
    ToolTip.text: root.tip
}
