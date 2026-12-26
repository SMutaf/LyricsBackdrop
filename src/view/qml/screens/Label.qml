import QtQuick

import "board.js" as Board
import "screens.js" as Screens

// The line on strips of embossed tape, stuck to an empty wall. Every line is a
// new one out of the machine, and pushes the last off the other side. Where it is known
// when each word is sung the tape is empty until then, and the word is pressed into it.
Item {
    id: root

    required property var s
    readonly property real lead: 0.12

    Rectangle {
        anchors.fill: parent
        color: root.s.options.background
    }

    component Page: Plate {
        id: page

        // A machine like this gives every letter the same room.
        readonly property var set: page.text === "" || rule.font.pixelSize !== 200 ? ({ rows: [], size: 100 })
            : Screens.blockOf(rule, page.timed ? page.capitals : root.s.capitals(page.text), { size: 190, width: 1300, most: 3, lead: 1 })
        readonly property var strips: page.set.rows.map(row => Board.rowOf(page.set.pieces.slice(row.from, row.to)))
        // Each letter is pressed with its word, one just behind another.
        function toneOf(tile) { return page.timed ? page.tone(Math.min(page.span, tile.s + 0.03 * tile.nth)) : "white"; }
        readonly property real each: /[\u3040-\u9fff\uac00-\ud7af]/.test(page.text) ? 1.08 : 0.8
        readonly property real size: Math.min(page.set.size, 168,
                                              1640 / (Math.max(1, ...page.strips.map(strip => strip.length)) * page.each + 0.9),
                                              (root.height - 120) / Math.max(1, page.strips.length) / 1.66)
        readonly property real tall: page.size * 1.46

        // Where in the picture strip i has its letters.
        function topOf(i) { return 6 + i * (page.tall + 4); }

        s: root.s
        softBy: page.size * 0.028
        onStripsChanged: page.renew()

        FontMetrics {
            id: rule
            font.family: "Bahnschrift"
            font.weight: 600
            font.pixelSize: 200
        }

        Repeater {
            model: page.strips

            delegate: Item {
                id: strip

                required property var modelData
                required property int index

                y: page.topOf(strip.index)

                Repeater {
                    model: strip.modelData

                    delegate: Text {
                        required property var modelData
                        required property int index

                        x: page.size * (0.45 + page.each * index)
                        y: page.tall / 2 + page.size * 0.35 - baselineOffset
                        width: page.size * page.each
                        horizontalAlignment: Text.AlignHCenter
                        text: modelData.letter
                        color: page.toneOf(modelData)
                        font.family: "Bahnschrift"
                        font.weight: 600
                        font.pixelSize: Math.max(1, page.size)
                        renderType: Text.CurveRendering
                    }
                }
            }
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    Repeater {
        model: 2

        delegate: Item {
            id: tapes

            required property int index

            readonly property var page: tapes.index === 0 ? even : other
            readonly property bool now: tapes.page.n === root.s.k
            readonly property int n: tapes.page.n

            width: root.width
            height: root.height
            z: tapes.now ? 1 : 0
            visible: tapes.page.there && !tapes.page.coming

            Repeater {
                model: tapes.page.strips.length

                delegate: Item {
                    id: tape

                    required property int index

                    readonly property int count: tapes.page.strips.length
                    readonly property int letters: tape.index < tape.count ? tapes.page.strips[tape.index].length : 0
                    readonly property real rest: (root.width - tape.width) / 2 + (Screens.hash(tapes.n * 5 + tape.index) - 0.5) * 60
                    readonly property real come: tapes.now ? Screens.inOut((root.s.age - 0.1 - tape.index * 0.1) / 0.5) : 1
                    readonly property real gone: tapes.now ? 0 : Screens.inOut((root.s.age / 0.45 - tape.index * 0.06) / 0.7)

                    width: tapes.page.size * (tapes.page.each * tape.letters + 0.9)
                    height: tapes.page.tall
                    x: tape.rest - (tape.rest + tape.width + 80) * (1 - tape.come) + (root.width - tape.rest + 120) * tape.gone
                    y: root.height / 2 + (tape.index - (tape.count - 1) / 2) * (tape.height + 34) - tape.height / 2
                    visible: tape.come > 0 && tape.gone < 1
                    // Leaning a little, round where the middle of the screen is.
                    transform: Rotation {
                        origin.x: root.width / 2 - tape.rest
                        origin.y: tape.height / 2
                        angle: (Screens.hash(tapes.n * 7 + tape.index * 3) - 0.5) * 1.95
                    }

                    Shade {
                        anchors.fill: parent
                        tone: Qt.alpha(root.s.options.shade, 0.42)
                        soft: 20
                        drop: 9
                    }

                    ShaderEffect {
                        readonly property real edge: 4

                        x: -edge
                        y: -edge
                        width: tape.width + 2 * edge
                        height: tape.height + 2 * edge

                        property var words: tapes.page.picture
                        property var soft: tapes.page.soft
                        property color plastic: root.s.options.tape
                        property color pressed: root.s.options.lyrics
                        property vector2d shape: Qt.vector2d(tape.width, tape.height)
                        property vector2d from: Qt.vector2d(0, tapes.page.topOf(tape.index))
                        property vector2d room: Qt.vector2d(root.width, root.height)
                        property vector4d told: tapes.page.told
                        property real margin: edge
                        property real grain: 1 / Math.max(0.01, root.s.pixel)

                        fragmentShader: "qrc:/lw/view/screen_label.frag.qsb"
                    }
                }
            }
        }
    }
}
