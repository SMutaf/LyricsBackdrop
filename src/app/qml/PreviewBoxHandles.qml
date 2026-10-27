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

    visible: root.drawn !== null && root.factor > 0

    EditorPalette { id: ui }

    Repeater {
        model: ["left", "right", "top", "bottom"]

        delegate: Rectangle {
            id: handle

            required property string modelData

            readonly property bool sideways: handle.modelData === "left"
                                             || handle.modelData === "right"

            width: handle.sideways ? 12 : 44
            height: handle.sideways ? 44 : 12
            radius: 6

            x: {
                if (handle.modelData === "left") {
                    return root.boxLeft - width / 2;
                }
                if (handle.modelData === "right") {
                    return root.boxLeft + root.boxWide - width / 2;
                }
                return root.boxLeft + root.boxWide / 2 - width / 2;
            }

            y: {
                if (handle.modelData === "top") {
                    return root.boxTop - height / 2;
                }
                if (handle.modelData === "bottom") {
                    return root.boxTop + root.boxTall - height / 2;
                }
                return root.boxTop + root.boxTall / 2 - height / 2;
            }

            color: area.pressed ? ui.accent : (area.containsMouse ? ui.hover : ui.raised)
            opacity: area.containsMouse || area.pressed ? 1.0 : 0.75

            border.width: 1
            border.color: area.pressed ? ui.accent : ui.line

            Behavior on color {
                ColorAnimation { duration: 90 }
            }

            MouseArea {
                id: area

                anchors.fill: parent
                anchors.margins: -6

                hoverEnabled: true
                preventStealing: true
                cursorShape: handle.sideways ? Qt.SizeHorCursor : Qt.SizeVerCursor

                property real grabX: 0
                property real grabY: 0
                property real startFraction: 0
                property int startAbove: 0
                property int startBelow: 0

                onPressed: function(mouse) {
                    const at = mapToItem(root, mouse.x, mouse.y);
                    grabX = at.x;
                    grabY = at.y;

                    startFraction = Number(editor.style.lyrics.widthFraction);
                    startAbove = Number(editor.style.lyrics.linesAbove);
                    startBelow = Number(editor.style.lyrics.linesBelow);

                    // One step to undo for the whole drag.
                    editor.beginGesture();
                }

                onPositionChanged: function(mouse) {
                    if (!pressed || !root.drawn || root.factor <= 0) {
                        return;
                    }

                    const at = mapToItem(root, mouse.x, mouse.y);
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

                function finish() {
                    editor.endGesture();
                }

                onReleased: finish()
                onCanceled: finish()
            }
        }
    }
}
