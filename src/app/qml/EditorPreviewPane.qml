import QtQuick
import "screen_sample.js" as Sample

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

    // Which of the three is open: "lyrics", "cards" or "themes". The words
    // are framed once clicked while their own section is open; a card shows
    // its outline while it is pointed at; on a theme the words are left
    // alone and the scene's things show theirs.
    property string mode: "lyrics"

    // The words, clicked on and so framed with their sizing knobs, until a
    // press somewhere else.
    property bool wordsPicked: false
    onModeChanged: root.wordsPicked = false

    // Pressed on the words or their card ("words"), or on what the theme
    // draws ("scene"): whose settings are wanted.
    signal picked(string thing)

    // Not wanted any more: "words", "card" or "scene".
    signal deleted(string thing)

    readonly property int screenWidth: Math.max(1, preview.screenSize.width)
    readonly property int screenHeight: Math.max(1, preview.screenSize.height)

    readonly property real factor: Math.min((width - ui.pad * 2) / screenWidth,
                                            (height - ui.pad * 2 - caption.height - 10)
                                            / screenHeight)

    // A soft shadow under the screen, so it sits on the stage rather than
    // being cut out of it. Thin veils, each a little wider than the one
    // before, rather than a blur: a blur would be redrawn under a preview
    // that never stops moving.
    Repeater {
        model: 14

        delegate: Rectangle {
            required property int index

            readonly property real spread: 1 + index * 1.5

            x: frame.x - spread
            y: frame.y - spread + 5
            width: frame.width + spread * 2
            height: frame.height + spread * 2
            radius: spread + 2
            color: "#000000"
            opacity: ui.dark ? 0.03 : 0.012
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
            // afterwards. The shaders and the ink are worked out at half the
            // screen's size: shown this small, the difference cannot be seen,
            // and it is a quarter of the work. The words stay sharp.
            Component.onCompleted: setSource("qrc:/lw/view/LyricsView.qml",
                                             {"lyrics": preview.lyrics,
                                              "sampleArt": Sample.art, "samplePalette": Sample.palette,
                                              "drawScale": 0.5})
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
            objectName: "previewArea"

            anchors.fill: parent
            hoverEnabled: true
            preventStealing: true
            acceptedButtons: Qt.LeftButton | Qt.RightButton

            property bool moving: false
            property real grabbedX: 0
            property real grabbedY: 0
            property real offsetAtGrabX: 0
            property real offsetAtGrabY: 0

            function overTheBox(x, y) {
                const drawn = view.item;
                // With no words and no card there is nothing there to press.
                if (!drawn || (!editor.hasLyricStyle && !editor.hasCard)) {
                    return false;
                }

                // The whole card when the words are in one -- its shape, not
                // only the room for the words inside it, which on some cards
                // is a small part of them -- and the words' box otherwise.
                // Never smaller than a fingertip, however small the box is
                // made, so it can always be taken hold of.
                const wide = Math.max(drawn.outerWidth * root.factor, 28);
                const tall = Math.max(drawn.outerHeight * root.factor, 28);
                const middleX = (drawn.outerX + drawn.outerWidth / 2) * root.factor;
                const middleY = (drawn.outerY + drawn.outerHeight / 2) * root.factor;
                return Math.abs(x - middleX) <= wide / 2 && Math.abs(y - middleY) <= tall / 2;
            }

            // Whether the words would be what a press there takes, with a
            // thing of the theme's there too: whichever of them is in front.
            function wordsComeFirst(x, y) {
                const stacking = editor.style.sceneStacking;
                if (!overTheBox(x, y) || stacking === "front") {
                    return false;
                }
                return stacking !== "middle" || !editor.hasCard || overTheLines(x, y);
            }

            // On the words themselves, rather than elsewhere on their card.
            function overTheLines(x, y) {
                const drawn = view.item;
                const across = x / root.factor - drawn.boxX;
                const down = y / root.factor - drawn.boxY;
                return across >= 0 && down >= 0 && across <= drawn.boxWidth && down <= drawn.boxHeight;
            }

            cursorShape: moving
                         ? Qt.ClosedHandCursor
                         : (overTheBox(mouseX, mouseY) ? Qt.OpenHandCursor : Qt.ArrowCursor)

            onPressed: function(mouse) {
                if (mouse.button === Qt.RightButton) {
                    const thing = !overTheBox(mouse.x, mouse.y) ? (editor.hasScene ? "scene" : "")
                                  : editor.hasCard && !overTheLines(mouse.x, mouse.y) ? "card" : "words";
                    if (thing !== "") {
                        stackingMenu.openFor(thing, mouse.x, mouse.y);
                    }
                    return;
                }

                if (!overTheBox(mouse.x, mouse.y)) {
                    root.wordsPicked = false;
                    // Anywhere else is the theme's, which is most often the
                    // whole screen.
                    if (editor.hasScene) {
                        root.picked("scene");
                    }
                    mouse.accepted = false;
                    return;
                }

                root.picked("words");
                root.wordsPicked = root.mode === "lyrics";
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

            enabled: root.mode === "lyrics"
            active: root.mode === "lyrics" && (editor.hasLyricStyle || editor.hasCard)
                    && (root.wordsPicked || dragArea.moving)

            drawn: view.item
            factor: root.factor
        }

        // A card's outline, while it is pointed at or dragged.
        Rectangle {
            readonly property var drawn: view.item
            readonly property bool here: root.mode === "cards" && drawn !== null && drawn.carded === true

            x: here ? drawn.outerX * root.factor : 0
            y: here ? drawn.outerY * root.factor : 0
            width: here ? drawn.outerWidth * root.factor : 0
            height: here ? drawn.outerHeight * root.factor : 0

            color: "transparent"
            border.width: 1
            border.color: "#ffffff"

            visible: here && opacity > 0.01
            opacity: here && (dragArea.moving
                              || (dragArea.containsMouse && dragArea.overTheBox(dragArea.mouseX, dragArea.mouseY)))
                     ? 0.45 : 0

            Behavior on opacity {
                NumberAnimation { duration: 140 }
            }
        }

        // And whatever the theme has that sits somewhere, dragged the same
        // way. Above the words' handles, but a press on the words goes
        // through to them, so the two can each be taken hold of.
        Repeater {
            // How many rather than which: the things themselves are read
            // again with every change, and a handle made anew in the middle
            // of a drag would let go.
            model: view.item !== null ? editor.style.places.length : 0

            delegate: PreviewRecordHandles {
                required property int index

                anchors.fill: parent

                which: index
                drawn: view.item
                factor: root.factor
                isOnTheWords: function(x, y) { return dragArea.wordsComeFirst(x, y); }
                onGrabbed: {
                    root.wordsPicked = false;
                    root.picked("scene");
                }
                onAsked: function(x, y) { stackingMenu.openFor("scene", x, y); }
            }
        }

        PreviewStackingMenu {
            id: stackingMenu

            stacking: editor.style.sceneStacking
            onDeleted: function(thing) { root.deleted(thing); }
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

            says: qsTr("Wallpaper")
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

            says: qsTr("Desktop icons")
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
    // both together. Two ways of saying it, the second for when there is not
    // room for the first.
    Text {
        id: caption

        anchors.left: switches.right
        anchors.leftMargin: ui.pad * 2
        anchors.right: parent.right
        anchors.rightMargin: ui.pad
        anchors.verticalCenter: switches.verticalCenter

        horizontalAlignment: Text.AlignRight
        elide: Text.ElideRight

        text: qsTr("Drag things to move them · click for settings · right-click for more")
              + "\u009c" + qsTr("Drag to move · click for settings")
        color: ui.textDim
        font.pixelSize: ui.smallFontSize
    }
}
