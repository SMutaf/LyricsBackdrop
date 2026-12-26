import QtQuick

// One row of words pulled out to the edges of its box, and no wider than letters
// can be and still be letters. The words of it can also be driven in one by one.
Item {
    id: root

    property string text
    property color color: "white"
    // Set at 200 pixels, and the ink of the words at that size.
    property font font
    property rect ink: Qt.rect(0, 0, 1, 1)

    // Where each of the words stands, where they come by themselves, how long ago one of
    // them came, by when and which it is, how long one takes and from how far.
    property var pieces: []
    property var since: null
    property real takes: 0.08
    property real away: 0

    readonly property real tall: root.height / Math.max(1, root.ink.height)
    readonly property real across: Math.min(root.width / Math.max(1, root.ink.width), root.tall * 1.9)

    Text {
        x: (root.width - root.ink.width * root.across) / 2 - root.ink.x * root.across
        y: -(baselineOffset + root.ink.y) * root.tall
        visible: root.pieces.length === 0
        text: visible ? root.text : ""
        color: root.color
        font: root.font
        renderType: Text.CurveRendering
        transform: Scale { xScale: root.across; yScale: root.tall }
    }

    Repeater {
        model: root.pieces.length

        delegate: Text {
            id: word

            required property int index
            readonly property var at: root.pieces[word.index] || ({ text: "", s: 0, x: 0, y: 0, wide: 1, tall: 1 })
            readonly property real come: root.since === null ? 1 : Math.max(0, Math.min(1, root.since(word.at.s, word.index) / root.takes))

            x: word.at.x + (1 - word.come * word.come) * root.away
            y: word.at.y - word.baselineOffset * word.at.tall
            visible: word.come > 0
            text: word.at.text
            color: root.color
            font: root.font
            renderType: Text.CurveRendering
            transform: Scale { xScale: word.at.wide; yScale: word.at.tall }
        }
    }
}
