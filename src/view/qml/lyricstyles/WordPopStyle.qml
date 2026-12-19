import QtQuick

// The words of the line arriving one after another, each with a small lift.
//
// Only when a line is sung is known, not when each of its words is, so the
// words do not wait for their own moments: they come in one after another
// as the line starts, a few hundredths of a second apart and all of them in
// within about a third of a second, so the line is whole before its first
// word is done. Each grows the last few per cent into place with a touch of
// overshoot. Nothing moves once the line is in.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    // Set here rather than bound, after the count is put back to none, so
    // the new words are made already waiting rather than already in.
    property var lineWords: []

    // How many of the words have come in. Counted up across the arrival,
    // which the words follow each with an animation of its own.
    property real arrivedCount: 1000

    onCurrentTextChanged: {
        const moving = root.host && root.host.moves && root.words.durationMs > 0;
        arrival.stop();
        root.arrivedCount = moving ? 0 : 1000;
        root.lineWords = root.currentText.trim().split(/\s+/).filter(word => word.length > 0);
        if (moving) {
            arrival.restart();
        }
    }
    Component.onCompleted: {
        root.lineWords = root.currentText.trim().split(/\s+/).filter(word => word.length > 0);
    }

    NumberAnimation {
        id: arrival

        target: root
        property: "arrivedCount"
        from: 0
        to: root.lineWords.length
        // Fifty milliseconds a word, and the last of them in by a third of a
        // second whatever the length of the line.
        duration: root.host.timed(Math.min(320, root.lineWords.length * 50))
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
            model: root.lineWords

            delegate: Item {
                id: word

                required property string modelData
                required property int index

                readonly property bool arrived: index < root.arrivedCount

                width: piece.width
                height: piece.height

                StyledWord {
                    id: piece

                    words: root.words
                    text: word.modelData + " "

                    restColor: root.host.activeColor
                    fillColor: root.host.activeColor

                    pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)

                    opacity: word.arrived ? 1.0 : 0.0
                    scale: word.arrived ? 1.0 : (1.0 - root.lift * 0.55)
                    y: word.arrived ? 0 : root.lift * piece.height * 0.5

                    Behavior on opacity {
                        enabled: root.host.moves && root.words.durationMs > 0
                        NumberAnimation {
                            duration: root.host.timed(120)
                            easing.type: Easing.OutCubic
                        }
                    }

                    // A few per cent past full size and back: the overshoot of
                    // a word that has landed, not a bounce.
                    Behavior on scale {
                        enabled: root.host.moves && root.lift > 0
                        NumberAnimation {
                            duration: root.host.timed(300)
                            easing.type: Easing.OutBack
                            easing.overshoot: 1.2
                        }
                    }

                    Behavior on y {
                        enabled: root.host.moves && root.lift > 0
                        NumberAnimation {
                            duration: root.host.timed(300)
                            easing.type: Easing.BezierSpline
                            easing.bezierCurve: [0.05, 0.7, 0.1, 1, 1, 1]
                        }
                    }
                }
            }
        }
    }
}
