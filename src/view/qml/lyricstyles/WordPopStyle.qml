import QtQuick

// The words of the line arriving one at a time, each with a small lift.
//
// Every word appears at the moment it is sung and settles immediately; how
// far it travels on the way in is the one setting this style has. Nothing
// moves once the line is in place, so a line that has arrived costs nothing
// to leave on screen.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    property real nowMs: 0

    // Right the moment it is created rather than at the first frame: a
    // style built while a song is halfway through a line starts halfway
    // through the line.
    Component.onCompleted: root.nowMs = root.lyrics.positionNowMs()

    FrameAnimation {
        running: root.host !== null && root.host.animationsEnabled && root.lyrics.playing
        onTriggered: root.nowMs = root.lyrics.positionNowMs()
    }

    Connections {
        target: root.lyrics

        function onActiveLineChanged() {
            root.nowMs = root.lyrics.positionNowMs();
        }

        function onPlaybackChanged() {
            root.nowMs = root.lyrics.positionNowMs();
        }
    }

    readonly property real lift: {
        if (!words || words.bounce === "none") {
            return 0.0;
        }
        return words.bounce === "playful" ? 0.55 : 0.22;
    }

    readonly property string currentText: {
        if (!lyrics || lyrics.activeLineIndex < 0
                || lyrics.activeLineIndex >= lyrics.lines.length) {
            return "";
        }
        return lyrics.lines[lyrics.activeLineIndex];
    }

    // A line wider than the box is drawn smaller rather than running out of
    // it. Scaled after it is laid out rather than by making the font smaller,
    // which would change the layout that is being measured.
    readonly property real fit: line.width > width && line.width > 0
                                ? width / line.width : 1.0

    Row {
        id: line

        anchors.verticalCenter: parent.verticalCenter

        // Laid out from the edge the document anchors its words to.
        anchors.left: root.words && root.words.textAlignment === "left"
                      ? parent.left : undefined
        anchors.right: root.words && root.words.textAlignment === "right"
                       ? parent.right : undefined
        anchors.horizontalCenter: !root.words || root.words.textAlignment === "center"
                                  ? parent.horizontalCenter : undefined

        spacing: 0

        scale: root.fit
        transformOrigin: root.words && root.words.textAlignment === "left"
                         ? Item.Left
                         : (root.words && root.words.textAlignment === "right"
                            ? Item.Right : Item.Center)

        Repeater {
            model: root.lyrics ? root.lyrics.activeWords : []

            delegate: Item {
                id: word

                required property var modelData

                readonly property bool arrived: root.nowMs >= modelData.startMs

                width: piece.width
                height: piece.height

                StyledWord {
                    id: piece

                    words: root.words
                    text: word.modelData.text + " "

                    restColor: root.host.activeColor
                    fillColor: root.host.activeColor

                    pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)

                    opacity: word.arrived ? 1.0 : 0.0
                    scale: word.arrived ? 1.0 : (1.0 - root.lift * 0.25)
                    y: word.arrived ? 0 : root.lift * piece.height * 0.5

                    Behavior on opacity {
                        enabled: root.host.animationsEnabled && root.words.durationMs > 0
                        NumberAnimation {
                            duration: Math.min(260, root.words.durationMs)
                            easing.type: root.host.easingType
                        }
                    }

                    Behavior on scale {
                        enabled: root.host.animationsEnabled && root.lift > 0
                        NumberAnimation {
                            duration: Math.min(260, root.words.durationMs)
                            easing.type: Easing.OutBack
                        }
                    }

                    Behavior on y {
                        enabled: root.host.animationsEnabled && root.lift > 0
                        NumberAnimation {
                            duration: Math.min(260, root.words.durationMs)
                            easing.type: Easing.OutCubic
                        }
                    }
                }
            }
        }
    }
}
