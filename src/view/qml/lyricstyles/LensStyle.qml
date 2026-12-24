import QtQuick
import "singing.js" as Singing

// The words on a drum turning behind a lens: the one being sung in front,
// large and pulled tall by the glass, the ones before and after going away
// above and below it. A line whose words are not timed is on the drum whole.
Sung {
    id: root

    frameWidth: 440
    frameHeight: 380
    weight: Font.ExtraBold

    // What is on the drum: words, and lines where they have none of their own.
    readonly property var turns: {
        const list = [];
        for (const line of root.lines) {
            if (line.timed) {
                for (const word of line.words) {
                    list.push({ s: word.s, line: line.n, whole: false, words: [word] });
                }
            } else {
                list.push({ s: line.s, line: line.n, whole: true, words: line.words });
            }
        }
        return list;
    }
    readonly property int turned: {
        let low = 0;
        let high = root.turns.length;
        while (low < high) {
            const middle = (low + high) >> 1;
            if (root.turns[middle].s <= root.now) {
                low = middle + 1;
            } else {
                high = middle;
            }
        }
        return low - 1;
    }
    readonly property var front: root.turned >= 0 ? root.turns[root.turned] : null
    readonly property real at: root.front === null ? -1
                               : root.turned - 1 + Singing.spring((root.now - root.front.s) / root.pace,
                                                                  root.front.whole ? 2 : 3.1, 0.78)

    // Shut while nothing is sung, and open again with the next line.
    readonly property real open: {
        if (root.front === null) {
            return 0;
        }
        const line = root.lines[root.front.line];
        const before = root.lines[root.front.line - 1];
        const fresh = before === undefined || before.rest > 0;
        return (1 - Singing.clamp(root.gone(line) / 0.35))
               * (fresh ? Singing.out3((root.now - line.s) / root.pace / 0.25) : 1);
    }

    // How much taller the glass pulls the middle, and so how much of the stage
    // above and below it is seen.
    readonly property real power: root.shaders ? 0.42 : 0
    readonly property real seen: root.down / 2 / (1 + root.power)

    Item {
        id: drum

        width: root.across
        height: root.down
        opacity: root.open
        visible: opacity > 0.003

        // Drawn as large as it is seen, and larger down than across: the lens
        // pulls it that way.
        layer.enabled: root.shaders
        layer.smooth: true
        layer.textureSize: Qt.size(Math.ceil(width * root.finely), Math.ceil(height * root.finely * 1.4))
        layer.effect: ShaderEffect {
            property var source

            // How far the glass reaches to either side, as a share of the
            // width.
            property real power: root.power
            property real reach: Math.min(0.5, 400 / root.across)
            fragmentShader: "qrc:/lw/view/word_lens.frag.qsb"
        }

        Repeater {
            model: 7

            delegate: Item {
                id: facet

                required property int index

                readonly property int here: root.turned - 3 + (((index - root.turned + 3) % 7) + 7) % 7
                readonly property var what: here >= 0 && here < root.turns.length ? root.turns[here] : null
                readonly property bool whole: what !== null && what.whole
                readonly property var placed: what ? root.set(what.words, whole
                                                              ? { size: 88, width: Math.min(800, root.across * 0.9),
                                                                  height: 108, rows: 2, step: 1.02 }
                                                              : { size: 136, width: Math.min(620, root.across * 0.86), rows: 1 })
                                                   : null

                readonly property real off: here - root.at
                readonly property real angle: off * (whole ? 0.66 : 0.56)
                readonly property real facing: Math.cos(Math.min(1.5, Math.abs(angle)))
                readonly property real near: Singing.clamp(1 - Math.abs(off))

                // Gone before the edge of the glass would cut it.
                readonly property real edge: Singing.clamp((root.seen - Math.abs(y - root.down / 2)
                                                            - (whole ? 24 : 20) * facing) / 26)

                visible: what !== null && Math.abs(angle) < 1.45 && opacity > 0.01
                x: root.across / 2
                y: root.down / 2 + Math.min(180, root.down * 0.43) * Math.sin(Singing.clamp(angle, -1.5, 1.5))
                opacity: Singing.lerp(0.5 * Math.pow(facing, 1.4), 1, near) * edge
                transform: Scale {
                    readonly property real by: Singing.lerp(facet.whole ? 0.5 : 0.56, 1, Math.pow(facet.near, 0.8))
                                               * (0.7 + 0.3 * facet.facing)
                    xScale: by
                    yScale: by * Math.pow(facet.facing, 0.75)
                }

                Repeater {
                    model: facet.placed ? facet.placed.words : []

                    delegate: SungWord {
                        required property var modelData

                        sung: root
                        text: modelData.t
                        size: modelData.size
                        x: modelData.x
                        y: modelData.y
                        color: facet.here === root.turned ? Singing.mixed(root.ink, root.accent, facet.near) : root.ink
                    }
                }
            }
        }
    }
}
