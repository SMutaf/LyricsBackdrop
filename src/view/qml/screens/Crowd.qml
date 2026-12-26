import QtQuick

import "screens.js" as Screens

// A full stand that holds up the words on cards, everybody turning over their own as
// the word comes. Where nobody sings the cards go down and a wave runs through them.
Item {
    id: root

    required property var s

    // How many people there are. A picture of a line has a point for each of them, and
    // is drawn four times as fine so that a letter is where most of it is.
    readonly property int across: Math.max(8, Math.round(root.width / 17.4))
    readonly property int deep: Math.max(8, Math.round(root.height / 22.5))
    readonly property real row: root.height / root.deep

    // The rows the roof hides, which is as much of the height whatever the display's
    // shape, and so more of them the higher it is; and the rows the words are held up in,
    // clear of it and of the foot.
    readonly property real roof: 0.071 * root.deep
    readonly property int first: Math.ceil(root.roof + 1.5)
    readonly property int rows: root.deep - root.first - Math.round(root.deep / 16)
    // The nearer people are larger, and the ones at either end of the foot are out of
    // sight: no word is held up there.
    readonly property real side: 0.047 * root.width

    FontMetrics {
        id: rule
        font.family: "Oswald"
        font.weight: 700
        font.pixelSize: 200
    }

    // The letters begin and end with a row of people. Otherwise a round one, which is a
    // little taller than the rest, would have a card or two to itself on top.
    function seated(pieces) {
        const capital = -rule.tightBoundingRect("H").y;
        return pieces.map(function (piece) {
            const rows = Math.max(3, Math.round(capital * piece.tall / root.row));
            return Object.assign({}, piece, { tall: rows * root.row / capital, y: Math.round(piece.y / root.row) * root.row });
        });
    }

    component Held: Said {
        id: held

        readonly property alias picture: source
        // The name of the song is held up before the first line and after the last.
        // In the silences between it would only be in the way of the wave.
        readonly property bool named: held.it.rest && (held.n === 0 || held.n === root.s.turns.length - 1)
        readonly property var pieces: held.text === "" || (held.it.rest && !held.named) || rule.font.pixelSize !== 200 || root.width < 200
            ? [] : root.seated(Screens.posterPiecesOf(rule, held.words.list.map(word => ({ text: root.s.capitals(word.text), space: word.space, s: word.s })),
                                                      sheet.width, sheet.height, 2.5 * root.row))

        s: root.s
        rests: true
        visible: true
        opacity: 1

        onPiecesChanged: source.scheduleUpdate()

        Item {
            id: drawn

            width: root.width
            height: root.height
            visible: false

            Rectangle {
                anchors.fill: parent
                color: "black"
            }

            Item {
                id: sheet

                objectName: "crowdSheet"
                x: root.side
                y: root.first * root.row
                width: root.width - 2 * root.side
                height: root.row * root.rows

                Repeater {
                    model: held.pieces.length

                    delegate: Text {
                        id: piece

                        required property int index
                        readonly property var at: held.pieces[piece.index] || { text: "", s: 0, x: 0, y: 0, wide: 1, tall: 1 }

                        x: piece.at.x
                        y: piece.at.y - baselineOffset * piece.at.tall
                        text: piece.at.text
                        color: Qt.rgba(1, Math.min(1, piece.at.s / 16), 0, 1)
                        font: rule.font
                        renderType: Text.CurveRendering
                        transform: Scale { xScale: piece.at.wide; yScale: piece.at.tall }
                    }
                }
            }
        }

        ShaderEffectSource {
            id: source

            sourceItem: drawn
            live: false
            visible: false
            smooth: true
            mipmap: true
            textureSize: Qt.size(root.across * 4, root.deep * 4)
            onTextureSizeChanged: source.scheduleUpdate()
        }
    }

    Held { id: even; index: 0 }
    Held { id: odd; index: 1 }

    ShaderEffect {
        id: stand

        readonly property bool second: root.s.k % 2 !== 0
        readonly property var other: stand.second ? even : odd
        readonly property bool resting: root.s.now.rest && !(stand.second ? odd : even).named

        anchors.fill: parent
        blending: false

        property var now: stand.second ? odd.picture : even.picture
        property var was: stand.second ? even.picture : odd.picture
        property color cards: root.s.options.cards
        property color lyrics: root.s.options.lyrics
        property color wave: root.s.options.wave
        property vector2d grid: Qt.vector2d(root.across, root.deep)
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real since: Math.max(0, root.s.into)
        property real gone: Math.max(0, root.s.into) + 0.14
        property real had: stand.other.n === root.s.k - 1 ? 1 : 0
        property real time: root.s.t
        // Up again a little before they are needed.
        property real down: !stand.resting ? 0
            : Screens.inOut((root.s.into - 0.55) / 0.7) * (1 - Screens.inOut((root.s.t - root.s.now.end + 0.75) / 0.6))
        // From one end to the other and back, and then a rest.
        property real along: {
            if (!root.s.now.rest) {
                return -9;
            }
            const u = Math.max(0, root.s.t - (root.s.now.t < 0 ? 0 : root.s.now.t + 0.9)) % 8;
            return root.s.now.end - root.s.t < 0.5 ? -9 : u < 1.6 ? u / 1.3 - 0.12 : u < 3.3 ? 1.12 - (u - 1.7) / 1.3 : -9;
        }

        fragmentShader: "qrc:/lw/view/screen_crowd.frag.qsb"
    }
}
