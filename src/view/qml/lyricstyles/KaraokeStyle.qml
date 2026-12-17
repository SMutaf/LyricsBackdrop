import QtQuick

// The line being sung, lit, with the next one waiting under it -- the way a
// karaoke screen keeps the next words in sight before they are sung.
//
// Only when a line is sung is known, not when each of its words is, so the
// whole line lights at once rather than word by word: a fill guessed across
// the words would drift from the singing. What moves is the hand-over: when
// the song reaches the waiting line it rises into the lit place and comes up
// to full strength, and the line after it fades in underneath -- one short
// movement a line, and nothing at all between lines.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    function lineAt(index) {
        return root.lyrics && index >= 0 && index < root.lyrics.lines.length ? root.lyrics.lines[index] : "";
    }

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property string currentText: root.lineAt(root.activeIndex)
    readonly property string nextText: root.lyrics && root.lyrics.activeLineIndex >= 0
                                       ? root.lineAt(root.activeIndex + 1) : root.lineAt(1)

    // How far the lit line has still to rise, from where the waiting line
    // was (one) to its own place (nought).
    property real rise: 0
    // How far the line after it has come up, out of nothing.
    property real arrive: 1

    onActiveIndexChanged: {
        if (root.host.moves && root.words.durationMs > 0) {
            handOver.restart();
        }
    }

    ParallelAnimation {
        id: handOver

        NumberAnimation {
            target: root; property: "rise"; from: 1; to: 0
            duration: Math.max(240, Math.min(520, root.words.durationMs))
            easing.type: Easing.BezierSpline; easing.bezierCurve: [0.05, 0.7, 0.1, 1, 1, 1]
        }
        NumberAnimation {
            target: root; property: "arrive"; from: 0; to: 1
            duration: Math.max(240, Math.min(520, root.words.durationMs))
            easing.type: Easing.OutCubic
        }
    }

    Column {
        id: lines

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter

        // Two lines taller than the box -- in a short card -- are set
        // smaller together, rather than the lower one losing its tails.
        scale: lines.height > root.height && lines.height > 0 ? root.height / lines.height : 1.0

        spacing: root.words ? root.words.lineSpacingPx : 0

        StyledLine {
            id: current

            width: parent.width
            visible: root.currentText !== ""

            words: root.words
            text: root.currentText
            // The host's, which is the album's colour when that is asked for.
            color: root.host.activeColor

            pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)

            // On its way up it is still partly the waiting line: lower, and
            // as dim and as small as that was.
            opacity: 1 - root.rise * (1 - root.words.inactiveOpacity)
            transformOrigin: root.words.textAlignment === "left" ? Item.Left
                             : root.words.textAlignment === "right" ? Item.Right : Item.Center
            scale: 1 - root.rise * (1 - root.words.inactiveScale / Math.max(0.01, root.words.activeScale))
            transform: Translate { y: root.rise * (current.height + lines.spacing) }
        }

        // And what is coming, so the next line is never a surprise.
        StyledLine {
            id: next

            width: parent.width

            visible: root.nextText !== ""
            opacity: root.words.inactiveOpacity * root.arrive

            words: root.words
            text: root.nextText
            color: root.words.inactiveColor

            pixelSize: Math.round(root.words.fontSizePx * root.words.inactiveScale)
        }
    }
}
