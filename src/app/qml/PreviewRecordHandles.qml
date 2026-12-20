import QtQuick

// One thing of the theme's in the preview -- a record, a heart, an orb, a row
// of bars: dragged where it should go. Its size is set in the settings, as
// every theme's is; the knobs in the preview are for the words alone.
//
// The same idea as the handles on the words. They are drawn in the preview's
// own pixels so they stay the same size however far the preview is scaled
// down, and what they write is in the document's terms: where the thing is
// as a fraction of the screen.
Item {
    id: root

    // The view drawing the scene, and which of the things in it that can be
    // moved this is. See StyleModel::places.
    property var drawn: null
    property int which: 0
    property real factor: 1.0

    // Whether a press at this point, in this item's pixels, is one on the
    // words or their card instead.
    property var isOnTheWords: function(x, y) { return false; }

    // Taken hold of, for the preview to let go of anything else it had.
    signal grabbed()

    // Pressed with the other button, at this point in this item's pixels.
    signal asked(real x, real y)

    readonly property var place: root.drawn !== null && root.factor > 0
                                 && root.which < editor.style.places.length
                                 ? editor.style.places[root.which] : null
    readonly property bool here: root.place !== null

    readonly property real screenWidth: root.here ? root.drawn.width : 1
    readonly property real screenHeight: root.here ? root.drawn.height : 1

    readonly property real wide: root.here
                                 ? (root.place.acrossOfHeight * root.screenHeight
                                    + root.place.acrossOfWidth * root.screenWidth) * root.factor
                                 : 0
    readonly property real tall: root.here ? root.place.down * root.screenHeight * root.factor : 0

    // Where it is: for a thing that stands on its place, never lower than
    // the floor, which is the top of the taskbar.
    readonly property real shownY: !root.here ? 0
                                   : root.place.stands
                                     ? Math.min(root.place.y, root.drawn.floorY / root.screenHeight)
                                     : root.place.y
    readonly property real middleX: root.here ? root.place.x * root.screenWidth * root.factor : 0
    readonly property real middleY: root.here
                                    ? root.shownY * root.screenHeight * root.factor
                                      - (root.place.stands ? root.tall / 2 : 0)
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

    // Dragging it. The whole thing is the handle, which is what it looks
    // like it should be.
    MouseArea {
        id: area

        objectName: "sceneHandle"

        // Never smaller than a fingertip, however small the thing is made,
        // so it can always be taken hold of.
        width: Math.max(root.wide, 28)
        height: Math.max(root.tall, 28)
        x: root.middleX - width / 2
        y: root.middleY - height / 2

        hoverEnabled: true
        preventStealing: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton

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

            if (mouse.button === Qt.RightButton) {
                root.asked(at.x, at.y);
                return;
            }

            holding = true;
            root.grabbed();
            grabbedX = at.x;
            grabbedY = at.y;

            atGrabX = root.place.x - root.place.base;
            atGrabY = root.shownY - root.place.base;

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
            const across = (at.x - grabbedX) / root.factor / root.screenWidth;
            const down = (at.y - grabbedY) / root.factor / root.screenHeight;

            // A thing that runs the whole way across only goes up and down.
            if (root.place.keyX !== "") {
                editor.setValue(root.place.id, root.place.keyX, atGrabX + across);
            }
            editor.setValue(root.place.id, root.place.keyY, atGrabY + down);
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
