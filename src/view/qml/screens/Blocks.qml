import QtQuick

import "screens.js" as Screens

// Every row of the line is a slab from edge to edge, one in the colour of the
// words on the ground and the next the other way round. They are driven in one
// after another, from one side and then the other. Where it is known when the words are
// sung the slabs come empty and each word is driven into its own.
Item {
    id: root

    required property var s

    // The old slabs stand until the new ones have covered them, so the ground is
    // only seen before the first line.
    Rectangle {
        anchors.fill: parent
        color: root.s.options.background
    }

    FontMetrics {
        id: rule
        font.family: "Oswald"
        font.weight: 700
        font.pixelSize: 200
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            readonly property var rows: turn.text === "" || rule.font.pixelSize !== 200 || root.width < 2 ? []
                : Screens.posterOf(rule, turn.timed ? turn.capitals : root.s.capitals(turn.text), root.width, root.height, 0)
            readonly property real all: turn.rows.reduce((sum, row) => sum + row.h, 0)
            readonly property real share: root.height / Math.max(1, turn.all)

            // The slab that begins, which is another one with every line if asked for.
            readonly property int first: root.s.options.swap ? turn.n % 2 : 0

            // Each slab shakes the ones that are in already as it lands, and each word does.
            readonly property real knock: {
                let sum = 0;
                for (let i = 0; i < turn.rows.length && turn.age < 2; ++i) {
                    const since = turn.age - i * 0.085 - 0.07;
                    sum += since > 0 ? 16 * Math.exp(-since * 16) * Math.sin(since * 70) : 0;
                }
                const word = turn.telling ? turn.late.y - 0.07 : 0;
                return sum + (word > 0 && word < 1 ? 13 * Math.exp(-word * 16) * Math.sin(word * 70) : 0);
            }

            s: root.s
            rests: true
            hold: 99
            z: turn.n === root.s.k ? 1 : 0

            Repeater {
                model: turn.rows

                delegate: Item {
                    id: slab

                    required property int index
                    required property var modelData

                    readonly property bool turned: (slab.index + turn.first) % 2 === 1
                    readonly property real come: turn.coming ? 1 : Screens.clamp((turn.age - slab.index * 0.085) / 0.07)
                    readonly property real above: slab.index === 0 ? 40 : 0
                    readonly property real below: slab.index === turn.rows.length - 1 ? 40 : 1

                    x: (1 - slab.come * slab.come) * root.width * ((slab.index + turn.n) % 2 ? 1 : -1)
                    y: slab.modelData.y * turn.share - (turn.rows[0].y * turn.share) + turn.knock
                    width: root.width
                    height: slab.modelData.h * turn.share
                    visible: slab.come > 0

                    Rectangle {
                        y: -slab.above
                        width: parent.width
                        height: parent.height + slab.above + slab.below
                        color: slab.turned ? root.s.options.lyrics : root.s.options.background
                        visible: !turn.coming
                    }

                    Fitted {
                        x: 34
                        y: 30
                        width: parent.width - 68
                        height: parent.height - 60
                        text: slab.modelData.text
                        ink: slab.modelData.ink
                        pieces: turn.timed && width > 1 ? Screens.rowPiecesOf(rule, slab.modelData, width, height) : []
                        since: turn.since
                        // From the side the next word is on, so that it goes over none.
                        away: root.width * (turn.fromRight ? -1 : 1)
                        font: rule.font
                        color: slab.turned ? root.s.options.background : root.s.options.lyrics
                    }
                }
            }
        }
    }
}
