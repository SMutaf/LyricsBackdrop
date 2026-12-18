import QtQuick

// Handles on the edges of the lyrics box, for sizing it where it stands.
//
// They are drawn in the preview's own pixels rather than the screen's, so
// they stay the same size however far the preview is scaled down; what they
// write is in the document's terms, like everything else here.
//
// Across is the width of the box. Down is the number of lines it holds,
// because that is what makes it tall: a box measured in pixels would stop
// matching the text the moment the font changed.
Item {
    id: root

    // The view drawing the box, which works out where it ended up. Null
    // until the preview has built it.
    property var drawn: null
    property real factor: 1.0

    readonly property real boxLeft: root.drawn ? root.drawn.boxX * root.factor : 0
    readonly property real boxTop: root.drawn ? root.drawn.boxY * root.factor : 0
    readonly property real boxWide: root.drawn ? root.drawn.boxWidth * root.factor : 0
    readonly property real boxTall: root.drawn ? root.drawn.boxHeight * root.factor : 0

    // Whether the pointer is over the words or one of them is being
    // dragged. The frame and the knobs show only then, and stay a moment
    // after, so they can be reached from the box; nothing is drawn over a
    // preview nobody is pointing at.
    property bool active: false
    property bool anyKnob: false
    readonly property bool shown: root.active || root.anyKnob || linger.running

    onActiveChanged: if (!root.active) linger.restart()
    onAnyKnobChanged: if (!root.anyKnob) linger.restart()

    Timer {
        id: linger
        interval: 700
    }

    visible: root.drawn !== null && root.factor > 0 && opacity > 0.01
    opacity: root.shown ? 1 : 0

    Behavior on opacity {
        NumberAnimation { duration: 140 }
    }

    // A thin frame round the box, so it is plain what the knobs belong to.
    Rectangle {
        x: root.boxLeft
        y: root.boxTop
        width: root.boxWide
        height: root.boxTall
        color: "transparent"
        border.width: 1
        border.color: "#ffffff"
        opacity: 0.35
    }

    Repeater {
        id: knobs

        model: ["left", "right", "top", "bottom"]

        // Whether any knob is pointed at or held.
        function busy() {
            for (let i = 0; i < knobs.count; ++i) {
                const knob = knobs.itemAt(i);
                if (knob !== null && (knob.hovered || knob.held)) {
                    return true;
                }
            }
            return false;
        }

        delegate: PreviewKnob {
            id: handle

            required property string modelData

            side: handle.modelData
            frame: root

            onHoveredChanged: root.anyKnob = knobs.busy()
            onHeldChanged: root.anyKnob = knobs.busy()
            edgeLength: handle.sideways ? root.boxTall : root.boxWide
            edgeX: handle.modelData === "left" ? root.boxLeft
                   : handle.modelData === "right" ? root.boxLeft + root.boxWide
                   : root.boxLeft + root.boxWide / 2
            edgeY: handle.modelData === "top" ? root.boxTop
                   : handle.modelData === "bottom" ? root.boxTop + root.boxTall
                   : root.boxTop + root.boxTall / 2

            property real grabX: 0
            property real grabY: 0
            property real startFraction: 0
            property int startAbove: 0
            property int startBelow: 0

            onGrabbed: function(at) {
                grabX = at.x;
                grabY = at.y;

                startFraction = Number(editor.style.lyrics.widthFraction);
                startAbove = Number(editor.style.lyrics.linesAbove);
                startBelow = Number(editor.style.lyrics.linesBelow);

                // One step to undo for the whole drag.
                editor.beginGesture();
            }

            onDragged: function(at) {
                if (!root.drawn || root.factor <= 0) {
                    return;
                }

                const acrossPx = (at.x - grabX) / root.factor;
                const downPx = (at.y - grabY) / root.factor;

                // How far the box's own edge moves when the box grows
                // depends on what it is anchored by: a box held by its
                // left edge grows only to the right.
                const anchorX = Number(root.drawn.anchorX);
                const screenWidth = Math.max(1, root.drawn.width);
                const rowHeight = Math.max(1, Number(root.drawn.rowHeight));

                if (handle.modelData === "left" && anchorX > 0.001) {
                    editor.setValue("lyrics", "widthFraction",
                                    startFraction - acrossPx / anchorX / screenWidth);
                } else if (handle.modelData === "right" && anchorX < 0.999) {
                    editor.setValue("lyrics", "widthFraction",
                                    startFraction + acrossPx / (1 - anchorX) / screenWidth);
                } else if (handle.modelData === "top") {
                    editor.setValue("lyrics", "linesAbove",
                                    startAbove + Math.round(-downPx / rowHeight));
                } else if (handle.modelData === "bottom") {
                    editor.setValue("lyrics", "linesBelow",
                                    startBelow + Math.round(downPx / rowHeight));
                }
            }

            onLetGo: editor.endGesture()
        }
    }
}
