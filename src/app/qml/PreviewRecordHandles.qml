import QtQuick

// The record in the preview, or the spectrum device: dragged where it should
// go. Its size is set in the settings, as every theme's is; the knobs in the
// preview are for the words alone.
//
// The same idea as the handles on the words. They are drawn in the preview's
// own pixels so they stay the same size however far the preview is scaled
// down, and what they write is in the document's terms: where the record is
// as a fraction of the screen, and how big across its height.
Item {
    id: root

    // The view drawing the scene, which works out where the record ended up.
    // Null until the preview has built it.
    property var drawn: null
    property real factor: 1.0

    // Whether a press at this point, in this item's pixels, is one on the
    // words instead. The words win where the two overlap: they are the
    // smaller thing, and the rest of the record is still there to grab.
    property var isOnTheWords: function(x, y) { return false; }

    // Taken hold of, for the preview to let go of anything else it had.
    signal grabbed()

    readonly property bool here: root.drawn !== null && root.factor > 0
                                 && root.drawn.recordPlace !== undefined
                                 && root.drawn.recordPlace.present === true

    // Which element the handles write to, and where it is in the preview.
    readonly property string recordId: root.here ? String(root.drawn.recordPlace.id) : ""

    readonly property real side: root.here
                                 ? Number(root.drawn.recordPlace.size) * root.drawn.height
                                   * root.factor
                                 : 0

    // The sleeve is what the size setting measures; the record slid out of
    // it makes the whole thing wider, and it is the whole thing that is
    // grabbed and sized.
    readonly property real slide: root.here
                                  ? Number(root.drawn.recordPlace.slideOut || 0) : 0
    readonly property real wide: root.side * (1 + root.slide)
    readonly property real middleX: root.here
                                    ? Number(root.drawn.recordPlace.x) * root.drawn.width
                                      * root.factor
                                    : 0
    readonly property real middleY: root.here
                                    ? Number(root.drawn.recordPlace.y) * root.drawn.height
                                      * root.factor
                                    : 0

    visible: root.here

    // Its outline, while it is pointed at or dragged, so it is plain what a
    // press there takes hold of. Not while the pointer is on the words,
    // which a press there would take instead.
    Rectangle {
        x: area.x
        y: area.y
        width: area.width
        height: area.height

        color: "transparent"
        border.width: 1
        border.color: "#ffffff"
        radius: 2

        opacity: area.holding
                 || (area.containsMouse
                     && !root.isOnTheWords(area.x + area.mouseX, area.y + area.mouseY))
                 ? 0.45 : 0

        Behavior on opacity {
            NumberAnimation { duration: 140 }
        }
    }

    // Dragging it. The whole record is the handle, which is what a record
    // looks like it should be.
    MouseArea {
        id: area

        // Never smaller than a fingertip, however small the record is made,
        // so it can always be taken hold of.
        width: Math.max(root.wide, 28)
        height: Math.max(root.side, 28)
        x: root.middleX - width / 2
        y: root.middleY - height / 2

        hoverEnabled: true
        preventStealing: true

        property real grabbedX: 0
        property real grabbedY: 0
        property real atGrabX: 0
        property real atGrabY: 0

        property bool holding: false

        // Over the words, the open hand is theirs.
        cursorShape: area.holding ? Qt.ClosedHandCursor : Qt.OpenHandCursor

        onPressed: function(mouse) {
            const at = mapToItem(root, mouse.x, mouse.y);
            if (root.isOnTheWords(at.x, at.y)) {
                mouse.accepted = false;
                return;
            }

            holding = true;
            root.grabbed();
            grabbedX = at.x;
            grabbedY = at.y;

            atGrabX = Number(root.drawn.recordPlace.x);
            atGrabY = Number(root.drawn.recordPlace.y);

            // One step to undo for the whole drag.
            editor.beginGesture();
        }

        onPositionChanged: function(mouse) {
            if (!holding || !root.here) {
                return;
            }

            const at = mapToItem(root, mouse.x, mouse.y);

            // Back from the preview's pixels to the screen's, and from
            // there to the fraction the document holds.
            const acrossPx = (at.x - grabbedX) / root.factor;
            const downPx = (at.y - grabbedY) / root.factor;

            editor.setValue(root.recordId, "x", atGrabX + acrossPx / root.drawn.width);
            editor.setValue(root.recordId, "y", atGrabY + downPx / root.drawn.height);
        }

        function finish() {
            if (holding) {
                holding = false;
                editor.endGesture();
            }
        }

        onReleased: finish()
        onCanceled: finish()
    }
}
