import QtQuick

// The record in the preview: dragged where it should go, and sized by the
// handles on its edge.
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

    EditorPalette { id: ui }

    // Dragging it. The whole record is the handle, which is what a record
    // looks like it should be.
    MouseArea {
        id: area

        x: root.middleX - root.wide / 2
        y: root.middleY - root.side / 2
        width: root.wide
        height: root.side

        hoverEnabled: true
        preventStealing: true

        cursorShape: area.pressed ? Qt.ClosedHandCursor : Qt.OpenHandCursor

        property real grabbedX: 0
        property real grabbedY: 0
        property real atGrabX: 0
        property real atGrabY: 0

        onPressed: function(mouse) {
            const at = mapToItem(root, mouse.x, mouse.y);
            grabbedX = at.x;
            grabbedY = at.y;

            atGrabX = Number(root.drawn.recordPlace.x);
            atGrabY = Number(root.drawn.recordPlace.y);

            // One step to undo for the whole drag.
            editor.beginGesture();
        }

        onPositionChanged: function(mouse) {
            if (!pressed || !root.here) {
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
            editor.endGesture();
        }

        onReleased: finish()
        onCanceled: finish()
    }

    // Sizing it, by the corner where a record has room beside it.
    Repeater {
        model: ["left", "right"]

        delegate: Rectangle {
            id: handle

            required property string modelData

            readonly property int way: handle.modelData === "left" ? -1 : 1

            width: 12
            height: 44
            radius: 6

            x: root.middleX + handle.way * root.wide / 2 - width / 2
            y: root.middleY - height / 2

            color: sizing.pressed ? ui.accent : (sizing.containsMouse ? ui.hover : ui.raised)
            opacity: sizing.containsMouse || sizing.pressed ? 1.0 : 0.75

            border.width: 1
            border.color: sizing.pressed ? ui.accent : ui.line

            Behavior on color {
                ColorAnimation { duration: 90 }
            }

            MouseArea {
                id: sizing

                anchors.fill: parent
                anchors.margins: -6

                hoverEnabled: true
                preventStealing: true
                cursorShape: Qt.SizeHorCursor

                property real grabbedX: 0
                property real sizeAtGrab: 0

                onPressed: function(mouse) {
                    grabbedX = mapToItem(root, mouse.x, mouse.y).x;
                    sizeAtGrab = Number(root.drawn.recordPlace.size);

                    editor.beginGesture();
                }

                onPositionChanged: function(mouse) {
                    if (!pressed || !root.here) {
                        return;
                    }

                    const at = mapToItem(root, mouse.x, mouse.y);
                    const acrossPx = (at.x - grabbedX) / root.factor;

                    // Sized about its middle, so a record grows where it
                    // stands rather than walking across the screen. The
                    // edge being dragged is the composition's, which is
                    // wider than the sleeve the size setting measures.
                    const grew = handle.way * 2 * acrossPx
                                 / (root.drawn.height * (1 + root.slide));

                    editor.setValue(root.recordId, "size", sizeAtGrab + grew);
                }

                function finish() {
                    editor.endGesture();
                }

                onReleased: finish()
                onCanceled: finish()
            }
        }
    }
}
