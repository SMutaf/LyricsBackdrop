import QtQuick
import "singing.js" as Singing

// Every row is a beam on its middle. A word lands on it and it tips, and the
// next ones bring it level again; it goes on rocking a little. At the end it
// tips right over and the words slide off.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 360
    weight: Font.ExtraBold

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            after: 0.4

            readonly property var placed: line ? root.set(line.words, { size: 92, width: Math.min(780, root.across * 0.8),
                                                                        height: root.down * 0.8, rows: 4, step: 1.32 }) : null
            readonly property var beams: {
                const out = [];
                for (const word of placed ? placed.words : []) {
                    if (out[word.row] === undefined) {
                        out[word.row] = { r: word.row, wide: placed.widths[word.row], words: [] };
                    }
                    out[word.row].words.push(word);
                }
                return out;
            }

            // Which way it tips over, and how far it has.
            readonly property int side: line !== null && line.n % 2 === 1 ? 1 : -1
            readonly property real tips: line ? Singing.clamp(root.leaving(line, 0.34) / 0.6) : 0

            // How each beam lies: each one takes some of it from the one over
            // it.
            readonly property var lies: {
                const out = [];
                if (!shown) {
                    return out;
                }
                let turn = 0;
                for (const beam of beams) {
                    let weighs = 0;
                    let push = 0;
                    for (const word of beam.words) {
                        const since = row.since(word) - 0.2;
                        weighs += word.x * word.w / (beam.wide * beam.wide) * 0.62 * Singing.spring(since, 0.95, 0.2);
                        if (since > 0) {
                            push += 11 * Math.exp(-4.2 * since) * Math.sin(13 * since);
                        }
                    }
                    turn = Singing.clamp(weighs, -0.17, 0.17) + 0.016 * Math.sin(root.now * 1.25 + beam.r * 1.4) + turn * 0.3
                           + side * 0.5 * Singing.in3(tips * 1.15 - beam.r * 0.05);
                    out.push({ turn: turn, push: push + root.down * 0.17 * Singing.in3(tips) });
                }
                return out;
            }

            Repeater {
                model: row.beams

                delegate: Item {
                    id: beam

                    required property var modelData

                    readonly property var lie: row.lies[modelData.r]
                    readonly property real since: row.since(modelData.words[0])

                    visible: since > 0
                    x: root.across / 2
                    y: root.down / 2 + (modelData.r - (row.beams.length - 1) / 2) * row.placed.step + (lie !== undefined ? lie.push : 0)
                    rotation: lie !== undefined ? lie.turn * 180 / Math.PI : 0
                    opacity: 1 - Singing.io3((row.tips - 0.25) / 0.65)

                    // How far over it a word is let go: a little under the row
                    // over it, or as high as there is room for.
                    readonly property real over: modelData.r > 0
                                                 ? row.placed.step * 0.36
                                                 : Math.min(root.down * 0.31,
                                                            Math.max(row.placed.step * 0.36, y - row.placed.size * 0.7))

                    Rectangle {
                        width: (beam.modelData.wide + 24) * Singing.out3(beam.since / 0.3)
                        height: Math.max(3, row.placed.size * 0.036)
                        x: -width / 2
                        y: row.placed.size * 0.52
                        color: root.accent
                        antialiasing: true
                    }

                    Repeater {
                        model: beam.modelData.words

                        delegate: SungWord {
                            id: word

                            required property var modelData

                            readonly property real since: row.since(modelData)
                            readonly property real falls: Singing.clamp(since / 0.2)
                            readonly property real hit: since - 0.2
                            readonly property real flat: hit > 0 ? 0.16 * Math.exp(-7 * hit) * Math.cos(17 * hit) : -0.08
                            readonly property real first: 0.5 + row.side * modelData.x / beam.modelData.wide

                            sung: root
                            text: modelData.t
                            size: modelData.size
                            x: modelData.x + row.side * root.across * 0.65 * Singing.in3(row.tips * (0.95 + 0.3 * first))
                            y: -beam.over * (1 - falls * falls)
                            opacity: Singing.clamp(since / (modelData.row > 0 ? 0.16 : 0.1))
                                     * Singing.clamp((root.across / 2 - Math.abs(x) - modelData.w / 2 + 30) / 60)
                            transform: Scale {
                                origin.y: word.size * 0.5
                                xScale: 1 + word.flat * 0.6
                                yScale: 1 - word.flat
                            }
                            color: row.timed ? Singing.mixed(root.accent, root.ink,
                                                             (since - 0.15) / Math.max(0.45, modelData.e - modelData.s)) : root.ink
                        }
                    }
                }
            }
        }
    }
}
