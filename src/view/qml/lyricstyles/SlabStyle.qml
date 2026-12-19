import QtQuick
import "linestyle.js" as LineStyle

// The line as a slab: a block of solid colour with the words in at most three
// rows, each stretched to the block's full width, the way a poster or a
// lyric video sets a hook. A short line is huge; a long one is squeezed.
//
// It changes only when a line starts, with a hard cut. The block and the
// words trade colours from line to line (accent on paper, paper on accent,
// accent on the panel), but never faster than a hard flash every 800 ms,
// however quick the lines come.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property var rows: LineStyle.rowsOf(root.currentText, 3)
    readonly property string family: root.words.fontFamily !== "" ? root.words.fontFamily : "Oswald"

    readonly property var pairs: [[root.host.accentColor, root.host.paperColor],
                                  [root.host.paperColor, root.host.accentColor],
                                  [root.host.panelColor, root.host.accentColor]]
    property int pair: 0
    property real swappedAt: 0

    onIndexChanged: {
        const now = Date.now();
        if (!root.host.moves) {
            root.pair = 0;
        } else if (now - root.swappedAt > 800) {
            root.pair = ((root.index % 3) + 3) % 3;
            root.swappedAt = now;
        }
        if (root.host.moves) {
            punch.restart();
        }
    }

    Rectangle {
        id: block

        anchors.centerIn: parent
        width: parent.width
        height: Math.min(parent.height, parent.width * 0.62)
        visible: root.currentText !== ""
        color: root.pairs[root.pair][0]

        Repeater {
            model: root.rows

            StretchedText {
                required property string modelData
                required property int index

                y: index * block.height / root.rows.length
                width: block.width
                height: block.height / root.rows.length

                text: modelData
                color: root.pairs[root.pair][1]
                family: root.family
            }
        }

        NumberAnimation {
            id: punch
            target: block
            property: "scale"
            from: 1.04
            to: 1.0
            duration: root.host.timed(90)
            easing.type: Easing.OutCubic
        }
    }
}
