import QtQuick

// The line typed out as it is sung, with the line before it fading above.
//
// How far through the line the typing is comes from the same word timing
// everything else uses, counted in characters, so the words appear at the
// speed they are sung rather than at a speed of their own.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    property real revealed: 0.0

    // Right the moment it is created rather than at the first frame: a
    // style built while a song is halfway through a line starts halfway
    // through the line.
    Component.onCompleted: root.revealed = root.lyrics.sungFractionNow()

    FrameAnimation {
        running: root.host !== null && root.host.animationsEnabled && root.lyrics.playing
        onTriggered: root.revealed = root.lyrics.sungFractionNow()
    }

    Connections {
        target: root.lyrics

        function onActiveLineChanged() {
            root.revealed = root.lyrics.sungFractionNow();
        }

        function onPlaybackChanged() {
            root.revealed = root.lyrics.sungFractionNow();
        }
    }

    readonly property string currentText: {
        if (!lyrics || lyrics.activeLineIndex < 0
                || lyrics.activeLineIndex >= lyrics.lines.length) {
            return "";
        }
        return lyrics.lines[lyrics.activeLineIndex];
    }

    readonly property string previousText: {
        if (!lyrics) {
            return "";
        }
        const previous = lyrics.activeLineIndex - 1;
        return previous >= 0 && previous < lyrics.lines.length ? lyrics.lines[previous] : "";
    }

    // The part of the line that has been sung, to the nearest character. A
    // line nobody has reached yet shows nothing rather than everything.
    readonly property string typed: {
        const whole = root.currentText;
        const upTo = Math.round(Math.max(0, Math.min(1, root.revealed)) * whole.length);
        return whole.substring(0, upTo);
    }

    Column {
        id: lines

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter

        // Two lines taller than the box -- in a short card -- are set
        // smaller together, rather than the lower one losing its tails.
        scale: lines.height > root.height && lines.height > 0 ? root.height / lines.height : 1.0

        spacing: root.words ? root.words.lineSpacingPx : 0

        // What was just sung, on its way out.
        StyledLine {
            width: parent.width

            visible: root.previousText !== ""
            opacity: root.words.inactiveOpacity

            words: root.words
            text: root.previousText
            color: root.words.inactiveColor

            pixelSize: Math.round(root.words.fontSizePx * root.words.inactiveScale)

            Behavior on opacity {
                enabled: root.host.animationsEnabled && root.words.durationMs > 0
                NumberAnimation {
                    duration: root.words.durationMs
                    easing.type: root.host.easingType
                }
            }
        }

        Item {
            width: parent.width
            height: typing.height

            StyledLine {
                id: typing

                width: parent.width

                words: root.words
                text: root.typed
                color: root.host.activeColor

                pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)
            }

            // The caret sits where the typing has reached, which is the end
            // of the text rather than the end of the line. Measured rather
            // than placed by the layout, so it never pushes the words it
            // follows along as it blinks.
            TextMetrics {
                id: typed

                text: root.typed
                font: typing.font
            }

            Rectangle {
                id: caret

                x: {
                    const where = root.words.textAlignment;
                    if (where === "left") {
                        return typed.width;
                    }
                    if (where === "right") {
                        return parent.width;
                    }
                    return (parent.width + typed.width) / 2;
                }

                y: Math.max(0, (typing.height - height) / 2)

                width: Math.max(1, Math.round(typing.pixelSize * 0.07))
                height: Math.round(typing.pixelSize * 1.1)

                // One row only: a caret measured along a line that has
                // wrapped would sit on the wrong row.
                visible: root.words.showCaret && root.currentText !== ""
                         && typed.width <= parent.width

                color: root.host.activeColor

                SequentialAnimation on opacity {
                    running: caret.visible && root.host.animationsEnabled
                    loops: Animation.Infinite

                    NumberAnimation { to: 0.15; duration: 480; easing.type: Easing.InOutQuad }
                    NumberAnimation { to: 1.0; duration: 480; easing.type: Easing.InOutQuad }
                }
            }
        }
    }
}
