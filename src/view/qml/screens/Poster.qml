import QtQuick

import "screens.js" as Screens

// A line set as a poster: every row stretched as wide as the room, and all of
// them together as high. Where it is known when its words are sung each can come by
// itself, drawn up out of the foot of its row.
Item {
    id: root

    property string text
    property string face: "Oswald"
    property int weight: 700
    property color color: "white"
    property real gap: 34
    // Cut out of a sheet, with bridges to hold the insides of the letters.
    property bool stencil: false

    // The line as its words, how long ago one of them came, by when and which it is, how
    // long one takes, and the colour of each by when it is sung, where they are not all in one.
    property var pieces: []
    property var since: null
    property real takes: 0.26
    property var tone: null

    readonly property bool apart: root.pieces.length > 0
    readonly property var rows: rule.font.pixelSize === 200 && root.width > 1 && root.height > 1
                                ? Screens.posterOf(rule, root.apart ? root.pieces : root.text, root.width, root.height, root.gap) : []
    readonly property var places: !root.apart ? [] : root.rows.reduce((list, row) => list.concat(
        Screens.rowPiecesOf(rule, row, root.width, row.h, true).map(piece => Object.assign(piece, { y: piece.y + row.y }))), [])

    FontMetrics {
        id: rule
        font.family: root.face
        font.weight: root.weight
        font.pixelSize: 200
    }

    // The bars that hold the insides of the letters of a text, in its own units.
    component Bridges: Repeater {
        id: bridges

        required property Text letters
        property rect ink
        property real across: 1
        property real tall: 1

        model: root.stencil ? Screens.bridgesOf(rule, bridges.letters.text) : []

        delegate: Rectangle {
            required property var modelData

            x: modelData.down ? modelData.x - width / 2 : modelData.x
            y: bridges.letters.baselineOffset + (modelData.down ? bridges.ink.y - 20 : -82)
            width: modelData.down ? 9 / bridges.across : modelData.w
            height: modelData.down ? bridges.ink.height + 40 : 9 / bridges.tall
            color: "black"
        }
    }

    Repeater {
        model: root.apart ? [] : root.rows

        delegate: Text {
            id: row

            required property var modelData

            readonly property rect ink: row.modelData.ink
            readonly property real tall: row.modelData.h / Math.max(1, row.ink.height)
            // As wide as the room, unless that would pull it out of shape.
            readonly property real across: Math.min(root.width / Math.max(1, row.ink.width), row.tall * 1.9)

            text: row.modelData.text
            color: root.color
            font: rule.font
            renderType: Text.CurveRendering

            x: -row.ink.x * row.across
            y: row.modelData.y - (row.baselineOffset + row.ink.y) * row.tall
            transform: Scale { xScale: row.across; yScale: row.tall }

            Bridges { letters: row; ink: row.ink; across: row.across; tall: row.tall }
        }
    }

    Repeater {
        model: root.places.length

        delegate: Text {
            id: word

            required property int index
            readonly property var at: root.places[word.index] || ({ text: "", s: 0, x: 0, y: 0, wide: 1, tall: 1, ink: Qt.rect(0, 0, 1, 1) })
            readonly property real come: root.since === null ? 1 : Screens.clamp(root.since(word.at.s, word.index) / root.takes)
            readonly property real high: word.at.tall * Screens.out(word.come, 3)

            x: word.at.x
            y: word.at.y - word.baselineOffset * word.high
            visible: word.come > 0
            text: word.at.text
            color: root.tone !== null ? root.tone(word.at.s) : root.color
            font: rule.font
            renderType: Text.CurveRendering
            transform: Scale { xScale: word.at.wide; yScale: word.high }

            Bridges { letters: word; ink: word.at.ink; across: word.at.wide; tall: word.at.tall }
        }
    }
}
