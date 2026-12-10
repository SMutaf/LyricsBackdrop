import QtQuick

// A fader that never keeps a value of its own.
//
// It reports where it was dragged to and waits to be told what the value
// became. That is what keeps dragging it from fighting the editor: the value
// shown is always the one in the document, so undoing a drag moves the cap
// back without anything here having to know that an undo happened.
//
// Drawn like the fader on a desk: a dark slot with a scale beside it, lit up
// to where the cap is, and a ridged cap to take hold of.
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

    implicitHeight: 30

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

    // The scale: a long mark every quarter, short ones between.
    Repeater {
        model: 21

        delegate: Rectangle {
            required property int index

            readonly property bool major: index % 5 === 0

            x: cap.width / 2 + root.travel * index / 20
            y: major ? 1 : 3
            width: 1
            height: major ? 6 : 3
            color: ui.textDim
            opacity: major ? 0.6 : 0.3
        }
    }

    // The slot, and the light along it up to the cap.
    Rectangle {
        id: slot

        x: cap.width / 2
        width: root.travel
        height: 6
        radius: 3
        anchors.verticalCenter: parent.verticalCenter
        anchors.verticalCenterOffset: 4

        color: ui.groove
        border.width: 1
        border.color: "#000000"

        Rectangle {
            x: 1
            y: 1
            width: Math.max(0, (parent.width - 2) * root.fraction)
            height: parent.height - 2
            radius: height / 2

            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "#2f6b45" }
                GradientStop { position: 1.0; color: ui.ledGreen }
            }
            opacity: 0.85
        }
    }

    // The cap: light grey, ridged, with the line across its middle that the
    // eye reads the position from.
    Rectangle {
        id: cap

        width: 16
        height: 24
        radius: 3
        x: root.travel * root.fraction
        anchors.verticalCenter: slot.verticalCenter

        border.width: 1
        border.color: "#0b0e12"

        gradient: Gradient {
            GradientStop { position: 0.0; color: area.pressed ? "#ffe29a" : "#f1f3f6" }
            GradientStop { position: 0.48; color: area.pressed ? "#f3c24f" : "#c9ced6" }
            GradientStop { position: 0.52; color: "#9aa1ab" }
            GradientStop { position: 1.0; color: area.pressed ? "#d9a52d" : "#b8bec7" }
        }

        Rectangle {
            anchors.centerIn: parent
            width: 2
            height: parent.height - 6
            color: "#1b1f25"
            opacity: 0.8
        }

        // A little shadow under it, so it stands on the desk.
        Rectangle {
            z: -1
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.height - 2
            width: parent.width - 2
            height: 4
            radius: 2
            color: "#000000"
            opacity: 0.45
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        preventStealing: true
        cursorShape: Qt.SizeHorCursor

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

        // A turn of the wheel nudges it by a step, or by a hundredth.
        onWheel: function(wheel) {
            const step = root.stepSize > 0 ? root.stepSize : root.span / 100;
            const next = Math.min(root.to, Math.max(root.from,
                                  root.value + (wheel.angleDelta.y > 0 ? step : -step)));
            if (next !== root.value) {
                root.gestureStarted();
                root.moved(next);
                root.gestureEnded();
            }
        }
    }
}
