import QtQuick

// The preview: the real view, drawn at the size of the real screen and then
// scaled down as a whole.
//
// Scaling the whole thing rather than laying it out smaller is what makes the
// preview worth anything. Every number in the document is in pixels of the
// real screen, so a margin of seventy-two pixels has to look here like
// seventy-two pixels will look there, and it only does if the preview is the
// screen with a smaller lens on it.
Item {
    id: root

    EditorPalette { id: ui }

    readonly property int screenWidth: Math.max(1, preview.screenSize.width)
    readonly property int screenHeight: Math.max(1, preview.screenSize.height)

    readonly property real factor: Math.min((width - ui.pad * 2) / screenWidth,
                                            (height - ui.pad * 2 - caption.height - 10)
                                            / screenHeight)

    // A soft shadow under the screen, so it sits on the stage rather than
    // being cut out of it. Three widening veils rather than a blur: a blur
    // would be redrawn under a preview that never stops moving.
    Repeater {
        model: 3

        delegate: Rectangle {
            required property int index

            readonly property int spread: 6 + index * 8

            x: frame.x - spread
            y: frame.y - spread + 10
            width: frame.width + spread * 2
            height: frame.height + spread * 2
            radius: spread + 4
            color: "#000000"
            opacity: 0.16 - index * 0.045
        }
    }

    Rectangle {
        id: frame

        width: root.screenWidth * Math.max(0.01, root.factor)
        height: root.screenHeight * Math.max(0.01, root.factor)

        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(ui.pad, (parent.height - caption.height - 10 - height) / 2)

        color: "#000000"
        clip: true

        border.width: 1
        border.color: "#1affffff"

        Loader {
            id: view

            width: root.screenWidth
            height: root.screenHeight

            transform: Scale {
                xScale: root.factor
                yScale: root.factor
            }

            // The view takes what it draws as a required property, so it has
            // to be supplied as the component is built rather than assigned
            // afterwards.
            Component.onCompleted: setSource("qrc:/lw/view/LyricsView.qml",
                                             {"lyrics": preview.lyrics})
        }

        // The real desktop's icons, over the words exactly as they are on
        // the desktop itself, so that placing the words around them is a
        // matter of looking rather than guessing.
        PreviewIcons {
            width: root.screenWidth
            height: root.screenHeight
            visible: preview.showIcons

            transform: Scale {
                xScale: root.factor
                yScale: root.factor
            }
        }

        // Dragging the words where they should go, which is the one thing
        // about position that is quicker done than described.
        //
        // The view works out where its box ended up and offers it; this
        // turns a drag across the preview back into the fractions the
        // document holds, so that a style keeps its proportions on a screen
        // of another size.
        MouseArea {
            id: dragArea

            anchors.fill: parent
            hoverEnabled: true
            preventStealing: true

            property bool moving: false
            property real grabbedX: 0
            property real grabbedY: 0
            property real offsetAtGrabX: 0
            property real offsetAtGrabY: 0

            function overTheBox(x, y) {
                const drawn = view.item;
                if (!drawn) {
                    return false;
                }

                const left = drawn.boxX * root.factor;
                const top = drawn.boxY * root.factor;
                return x >= left && y >= top
                       && x <= left + drawn.boxWidth * root.factor
                       && y <= top + drawn.boxHeight * root.factor;
            }

            cursorShape: moving
                         ? Qt.ClosedHandCursor
                         : (overTheBox(mouseX, mouseY) ? Qt.OpenHandCursor : Qt.ArrowCursor)

            onPressed: function(mouse) {
                if (!overTheBox(mouse.x, mouse.y)) {
                    mouse.accepted = false;
                    return;
                }

                moving = true;
                grabbedX = mouse.x;
                grabbedY = mouse.y;
                offsetAtGrabX = Number(editor.style.lyrics.offsetX);
                offsetAtGrabY = Number(editor.style.lyrics.offsetY);

                // One step to undo for the whole drag.
                editor.beginGesture();
            }

            onPositionChanged: function(mouse) {
                if (!moving) {
                    return;
                }

                const drawn = view.item;
                if (!drawn || root.factor <= 0) {
                    return;
                }

                // Back from pixels of the preview to pixels of the real
                // screen, and from there to a fraction of the room the box
                // has to move in.
                const acrossPx = (mouse.x - grabbedX) / root.factor;
                const downPx = (mouse.y - grabbedY) / root.factor;

                if (drawn.areaWidth > 0) {
                    editor.setValue("lyrics", "offsetX",
                                    offsetAtGrabX + acrossPx / drawn.areaWidth);
                }
                if (drawn.areaHeight > 0) {
                    editor.setValue("lyrics", "offsetY",
                                    offsetAtGrabY + downPx / drawn.areaHeight);
                }
            }

            function finish() {
                if (moving) {
                    moving = false;
                    editor.endGesture();
                }
            }

            onReleased: finish()
            onCanceled: finish()
        }

        // Last, so that a press on a handle is a size rather than a move:
        // the handles sit on the edges of the box, which is also where the
        // dragging starts.
        PreviewBoxHandles {
            anchors.fill: parent

            drawn: view.item
            factor: root.factor
        }

        // And the record, which is dragged and sized the same way. Above
        // the words' handles because it is the thing you reach for first in
        // a scene that has one.
        PreviewRecordHandles {
            anchors.fill: parent

            drawn: view.item
            factor: root.factor
        }
    }

    // Whether the wallpaper and the icons are drawn. The wallpaper is off
    // until asked for, since it is a large picture to decode; a preview of
    // a desktop with no icons in it is also worth having.
    Row {
        id: switches

        anchors.left: parent.left
        anchors.leftMargin: ui.pad
        anchors.bottom: parent.bottom
        anchors.bottomMargin: ui.pad - 4

        spacing: 8

        EditorToggle {
            width: 34
            anchors.verticalCenter: parent.verticalCenter

            checked: preview.showWallpaper
            onToggled: function(state) { preview.showWallpaper = state; }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter

            text: qsTr("Wallpaper")
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }

        Item {
            width: 10
            height: 1
            visible: desktopIcons.any
        }

        EditorToggle {
            width: 34
            anchors.verticalCenter: parent.verticalCenter
            visible: desktopIcons.any

            checked: preview.showIcons
            onToggled: function(state) { preview.showIcons = state; }
        }

        Text {
            anchors.verticalCenter: parent.verticalCenter
            visible: desktopIcons.any

            text: qsTr("Desktop icons")
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }
    }

    // To the right of the switches, never under them: centred on the pane
    // on its own, it ran into them as soon as the pane was narrower than
    // both together. Shortened rather than overlapping when there is not
    // room for all of it.
    Text {
        id: caption

        anchors.left: switches.right
        anchors.leftMargin: ui.pad * 2
        anchors.right: parent.right
        anchors.rightMargin: ui.pad
        anchors.verticalCenter: switches.verticalCenter

        horizontalAlignment: Text.AlignRight
        elide: Text.ElideRight

        text: qsTr("%1 · %2×%3 · the words are a placeholder song, "
                   + "and can be dragged")
                  .arg(editor.styleName)
                  .arg(root.screenWidth)
                  .arg(root.screenHeight)
        color: ui.textDim
        font.pixelSize: ui.smallFontSize
    }
}
