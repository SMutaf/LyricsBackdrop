import QtQuick
import QtQuick.Effects

import "screens.js" as Screens
import "../lyricstyles/singing.js" as Singing

// A line set in rows round one height, as large as there is room for. The rows
// can each be moved, cut or faded by whoever uses them, and so can the words, where
// it is known when each is sung.
Item {
    id: root

    property string text
    property string face
    property int weight: 600
    property real size: 120
    property real room: 1000
    property real tall: 0
    property int most: 4
    property real lead: 1.14
    // The letters a little closer, for a face drawn for small sizes.
    property real tight: 0
    property color color: "white"

    // Where the rows stand: from the left at nothing, round it when centred.
    property bool centred: false

    readonly property alias set: root.block
    // The rule's own font is asked first, so that this is worked out again once the
    // face is known.
    readonly property var block: root.text === "" || rule.font.pixelSize !== 200 ? ({ size: root.size, lead: root.size, rows: [], w: 0, h: 0 })
        : Screens.blockOf(rule, root.apart ? root.pieces : root.text,
                          { size: root.size, width: root.room, high: root.tall, most: root.most, lead: root.lead })

    // What a row does as it comes and goes: how far down it is, how much of it
    // is seen, and whether it is cut to its own place.
    property var drop: null
    property bool cut: false

    // The line as its words, each of which then stands by itself in the same place and
    // comes by itself: how long ago that was, by when and which it is, and how long one
    // takes. From nothing to one on its way in, how far down it still is and how much of
    // it is seen, whether it is uncovered from where it is read from, and how far out of
    // focus it is as it sets out.
    property var pieces: []
    property var since: null
    property real takes: 0.42
    property var sink: null
    property var seen: null
    property bool unveiled: false
    property real haze: 0
    // The colour of each by when it is sung, where they are not all in one.
    property var tone: null

    readonly property bool apart: root.pieces.length > 0
    readonly property var places: root.apart && root.block.rows.length > 0 ? Screens.placesOf(rule, root.block.pieces, root.block) : []

    // Made ready a row at a time, a frame each, for a line that is not on yet:
    // large letters take a moment to make.
    property bool ahead: false
    property int made: 99

    onBlockChanged: root.made = 0

    FrameAnimation {
        running: root.ahead && root.made < Math.max(root.block.rows.length, root.places.length)
        onTriggered: ++root.made
    }

    FontMetrics {
        id: rule
        font.family: root.face
        font.weight: root.weight
        font.pixelSize: 200
        font.letterSpacing: root.tight * 200
        font.variableAxes: Screens.cutOf(root.face, root.weight)
    }

    Repeater {
        model: root.apart ? [] : root.block.rows

        delegate: Item {
            id: row

            required property int index
            required property var modelData

            readonly property real base: Screens.baseOf(root.block, 0, row.index)
            readonly property real size: root.block.size

            x: (root.centred ? -row.modelData.w / 2 : 0) - row.size * 0.08
            y: row.base - row.size
            width: row.modelData.w + row.size * 0.2
            height: row.size * 1.34
            clip: root.cut
            visible: !root.ahead || row.index < root.made

            Text {
                x: row.size * 0.08
                y: row.size - baselineOffset + (root.drop !== null ? root.drop(row.index, root.block.lead) : 0)
                text: row.modelData.text
                color: root.color
                font.family: root.face
                font.weight: root.weight
                font.pixelSize: row.size
                font.letterSpacing: root.tight * row.size
                font.variableAxes: Screens.cutOf(root.face, root.weight)
                renderType: Text.CurveRendering
            }
        }
    }

    Repeater {
        model: root.places.length

        delegate: Item {
            id: word

            required property int index
            readonly property var at: root.places[word.index] || ({ text: "", s: 0, row: 0, x: 0, y: 0, w: 1 })
            readonly property var row: root.block.rows[word.at.row] || ({ w: 0 })

            readonly property real size: root.block.size
            readonly property real come: root.since === null ? 1 : Screens.clamp(root.since(word.at.s, word.index) / root.takes)
            readonly property real full: word.at.w + word.size * 0.2
            readonly property real bare: root.unveiled ? word.full * Screens.inOut(word.come) : word.full
            readonly property bool fromRight: root.unveiled && Singing.way(root.text) < 0

            x: word.at.x + (root.centred ? 0 : word.row.w / 2) - word.size * 0.08 + (word.fromRight ? word.full - word.bare : 0)
            y: word.at.y - word.size
            width: word.bare
            height: word.size * 1.34
            clip: root.cut || word.bare < word.full
            visible: (!root.ahead || word.index < root.made) && (word.come > 0 || root.seen !== null)
            opacity: root.seen !== null ? root.seen(word.come) : 1

            layer.enabled: root.haze > 0 && word.come > 0 && word.come < 1
            layer.smooth: true
            layer.effect: MultiEffect {
                blurEnabled: true
                blurMax: 32
                blur: Math.min(1, root.haze * (1 - Screens.smooth(0, 1, word.come)) / 26)
            }

            Text {
                x: word.size * 0.08 - (word.fromRight ? word.full - word.bare : 0)
                y: word.size - baselineOffset + (root.drop !== null ? root.drop(word.at.row, root.block.lead) : 0)
                   + (root.sink !== null ? root.sink(word.come, root.block.lead) : 0)
                text: word.at.text
                color: root.tone !== null ? root.tone(word.at.s) : root.color
                font.family: root.face
                font.weight: root.weight
                font.pixelSize: word.size
                font.letterSpacing: root.tight * word.size
                font.variableAxes: Screens.cutOf(root.face, root.weight)
                renderType: Text.CurveRendering
            }
        }
    }
}
