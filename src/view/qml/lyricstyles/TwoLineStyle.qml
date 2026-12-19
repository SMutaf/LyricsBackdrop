import QtQuick

// Two rows, the way a desktop lyrics bar shows them: the upper row against
// the left, the lower against the right, and the song taking turns between
// them.
//
// The line being sung is lit on its row; the other row already holds the
// line that comes next, dim. When the song reaches it, that row lights and
// the row that was lit goes dim and changes to the line after -- so the eye
// always knows where the next words are before they are sung.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property bool moving: root.host !== null && root.host.animationsEnabled && root.words.durationMs > 0

    function lineAt(index) {
        return root.lyrics && index >= 0 && index < root.lyrics.lines.length ? root.lyrics.lines[index] : "";
    }

    // Never more than a sixth of the box, or a short box is all gap.
    readonly property real gap: root.words ? Math.min(root.height / 6,
                                                      Math.max(root.words.lineSpacingPx, root.words.fontSizePx * 0.4))
                                           : 10

    // One of the two copies of a row's words that take turns on it.
    component Words: StyledLine {
        readonly property bool upper: lane === null || lane.which === 0
        readonly property bool lit: lane !== null && lane.lit
        property var lane: null
        text: ""

        width: parent.width
        opacity: 0
        visible: opacity > 0.001
        words: Object.assign({}, root.words, {
            textAlignment: upper ? "left" : "right",
            maxWrappedRows: 2
        })
        color: lit ? root.host.activeColor : root.words.inactiveColor
        pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)
        // Each lane has half the box, less the gap between them.
        room: Math.max(1, (root.height - root.gap) / 2)

        transformOrigin: upper ? Item.Left : Item.Right
        scale: lit ? 1.0 : root.words.inactiveScale

        Behavior on color {
            enabled: root.moving
            ColorAnimation { duration: root.words.durationMs; easing.type: Easing.OutCubic }
        }
        // The only part of it that moves; the rest is light and dark.
        Behavior on scale {
            enabled: root.moving && root.host.moves
            NumberAnimation {
                duration: root.words.durationMs
                easing.type: Easing.BezierSpline; easing.bezierCurve: [0.05, 0.7, 0.1, 1, 1, 1]
            }
        }
    }

    component Lane: Item {
        id: lane

        // Which of the two rows: nought above, one below.
        property int which: 0

        readonly property bool lit: root.activeIndex % 2 === lane.which
        readonly property string wanted: lane.lit ? root.lineAt(root.activeIndex)
                                                  : root.lineAt(root.activeIndex + 1)
        // A row that changes its words takes the new ones over the old in
        // one movement, both on screen for it, so the row is never empty; a
        // row that only lights keeps them.
        property int front: 0

        onWantedChanged: {
            const coming = lane.front === 0 ? second : first;
            const going = lane.front === 0 ? first : second;
            coming.text = lane.wanted;
            lane.front = 1 - lane.front;
            if (!root.moving) {
                swap.stop();
                coming.opacity = 1;
                going.opacity = 0;
                return;
            }
            fadeIn.target = coming;
            fadeOut.target = going;
            swap.restart();
        }
        Component.onCompleted: {
            first.text = lane.wanted;
            first.opacity = 1;
        }

        ParallelAnimation {
            id: swap

            NumberAnimation {
                id: fadeIn; property: "opacity"; to: 1.0
                duration: Math.round(root.words.durationMs * 0.8)
                easing.type: Easing.BezierSpline; easing.bezierCurve: [0.05, 0.7, 0.1, 1, 1, 1]
            }
            NumberAnimation {
                id: fadeOut; property: "opacity"; to: 0.0
                duration: Math.round(root.words.durationMs * 0.55)
                easing.type: Easing.BezierSpline; easing.bezierCurve: [0.3, 0, 0.8, 0.15, 1, 1]
            }
        }

        width: root.width * 0.86
        height: Math.max(first.height, second.height)
        x: lane.which === 0 ? 0 : root.width - lane.width

        Words { id: first; lane: lane }
        Words { id: second; lane: lane }

        opacity: lane.lit ? 1.0 : root.words.inactiveOpacity

        Behavior on opacity {
            enabled: root.moving
            NumberAnimation { duration: root.words.durationMs; easing.type: Easing.OutCubic }
        }
    }

    Lane {
        which: 0
        y: root.height / 2 - height - root.gap / 2
    }

    Lane {
        which: 1
        y: root.height / 2 + root.gap / 2
    }
}
