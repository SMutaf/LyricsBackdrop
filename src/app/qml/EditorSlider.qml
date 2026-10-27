import QtQuick

// A slider that never sets its own value.
//
// It reports where it was dragged to and waits to be told what the value
// became. That is what keeps dragging it from fighting the editor: the value
// shown is always the one in the document, so undoing a drag moves the handle
// back without anything here having to know that an undo happened.
Item {
    id: root

    property real from: 0
    property real to: 1
    property real stepSize: 0
    property real value: 0

    // Dragging is one step to undo, not one per pixel.
    signal gestureStarted()
    signal gestureEnded()
    signal moved(real value)

    implicitHeight: 22

    EditorPalette { id: ui }

    readonly property real span: Math.max(1e-6, to - from)
    readonly property real fraction: Math.min(1.0, Math.max(0.0, (value - from) / span))

    // The handle travels between the ends of the track, not between the edges
    // of the item, or it would hang off both sides.
    readonly property real travel: Math.max(0, width - handle.width)

    function moveTo(x) {
        if (root.travel <= 0) {
            return;
        }

        const reached = Math.min(1.0, Math.max(0.0, (x - handle.width / 2) / root.travel));
        let next = root.from + reached * root.span;

        if (root.stepSize > 0) {
            next = root.from + Math.round((next - root.from) / root.stepSize) * root.stepSize;
        }

        next = Math.min(root.to, Math.max(root.from, next));
        if (next !== root.value) {
            root.moved(next);
        }
    }

    Rectangle {
        id: track

        x: handle.width / 2
        width: root.travel
        height: 4
        radius: 2
        anchors.verticalCenter: parent.verticalCenter

        color: ui.line

        Rectangle {
            width: parent.width * root.fraction
            height: parent.height
            radius: parent.radius
            color: ui.accent
        }
    }

    Rectangle {
        id: handle

        width: 16
        height: 16
        radius: width / 2
        x: root.travel * root.fraction
        anchors.verticalCenter: parent.verticalCenter

        color: area.pressed || area.containsMouse ? ui.accent : ui.text
        border.width: area.pressed || area.containsMouse ? 0 : 3
        border.color: ui.accent

        Behavior on color {
            ColorAnimation { duration: 90 }
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        preventStealing: true
        cursorShape: Qt.PointingHandCursor

        onPressed: function(mouse) {
            root.gestureStarted();
            root.moveTo(mouse.x);
        }

        onPositionChanged: function(mouse) {
            if (pressed) {
                root.moveTo(mouse.x);
            }
        }

        onReleased: root.gestureEnded()
        onCanceled: root.gestureEnded()
    }
}
