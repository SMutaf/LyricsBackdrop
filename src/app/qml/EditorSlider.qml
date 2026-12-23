import QtQuick

// A fader that never keeps a value of its own.
//
// It reports where it was dragged to and waits to be told what the value
// became. That is what keeps dragging it from fighting the editor: the value
// shown is always the one in the document, so undoing a drag moves the cap
// back without anything here having to know that an undo happened.
//
// Drawn as a hairline track lit up to where the knob is, and a small disc to
// take hold of.
Item {
    id: root

    property real from: 0
    property real to: 1
    property real stepSize: 0
    property real value: 0

    // What it sets, for a screen reader to say.
    property string says: ""

    // Dragging is one step to undo, not one per pixel.
    signal gestureStarted()
    signal gestureEnded()
    signal moved(real value)

    implicitHeight: 24

    EditorPalette { id: ui }

    readonly property real span: Math.max(1e-6, to - from)
    readonly property real fraction: Math.min(1.0, Math.max(0.0, (value - from) / span))

    // The cap travels between the ends of the slot, not between the edges of
    // the item, or it would hang off both sides.
    readonly property real travel: Math.max(0, width - cap.width)

    function moveTo(x) {
        if (root.travel <= 0) {
            return;
        }

        const reached = Math.min(1.0, Math.max(0.0, (x - cap.width / 2) / root.travel));
        let next = root.from + reached * root.span;

        if (root.stepSize > 0) {
            next = root.from + Math.round((next - root.from) / root.stepSize) * root.stepSize;
        }

        next = Math.min(root.to, Math.max(root.from, next));
        if (next !== root.value) {
            root.moved(next);
        }
    }

    // One step along from the keyboard, or a hundredth of the way. The wheel
    // is left to the page: it would change whatever slider the page scrolled
    // under the pointer.
    function nudge(steps) {
        const step = root.stepSize > 0 ? root.stepSize : root.span / 100;
        const next = Math.min(root.to, Math.max(root.from, root.value + steps * step));
        if (next !== root.value) {
            root.gestureStarted();
            root.moved(next);
            root.gestureEnded();
        }
    }

    activeFocusOnTab: true
    Accessible.role: Accessible.Slider
    Accessible.name: root.says
    Accessible.onIncreaseAction: root.nudge(1)
    Accessible.onDecreaseAction: root.nudge(-1)
    Keys.onLeftPressed: root.nudge(-1)
    Keys.onDownPressed: root.nudge(-1)
    Keys.onRightPressed: root.nudge(1)
    Keys.onUpPressed: root.nudge(1)

    Rectangle {
        anchors.fill: parent
        radius: ui.radius
        color: "transparent"
        border.width: 2
        border.color: ui.text
        visible: root.activeFocus
    }

    // The track, lit in the ink up to the knob.
    Rectangle {
        id: slot

        x: cap.width / 2
        width: root.travel
        height: 2
        radius: 1
        anchors.verticalCenter: parent.verticalCenter

        color: ui.track

        Rectangle {
            width: parent.width * root.fraction
            height: parent.height
            radius: 1
            color: ui.accent
        }
    }

    // The knob: a small disc in the ink, ringed with the panel so it stands
    // off the track, and a little larger while it is held.
    Rectangle {
        id: cap

        width: 12
        height: 12
        radius: 6
        x: root.travel * root.fraction
        anchors.verticalCenter: slot.verticalCenter

        color: ui.accent
        border.width: 3
        border.color: ui.panel
        scale: area.pressed ? 1.25 : (area.containsMouse ? 1.1 : 1.0)

        Behavior on scale {
            NumberAnimation { duration: 90 }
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
