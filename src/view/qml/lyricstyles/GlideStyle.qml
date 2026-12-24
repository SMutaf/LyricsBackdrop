import QtQuick
import "singing.js" as Singing

// A few words at a time sweeping in from one side with a streak behind them,
// slowing almost to rest while a light passes over the letters, and off at
// the other side as the next come. A line whose words are not timed comes in
// its rows, from either side at once.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 260
    weight: Font.Bold

    readonly property color dim: Singing.mixed(root.ink, Qt.rgba(root.ink.r * 0.62, root.ink.g * 0.66, root.ink.b * 0.76, 1), 0.5)
    readonly property color spark: Singing.mixed(root.ink, root.accent, 0.55)

    // A timed line in phrases of two or three words, none of them one short
    // word left over by itself.
    function phrases(line) {
        const out = [];
        let held = [];
        line.words.forEach((word, i) => {
            held.push(word);
            const letters = held.reduce((sum, one) => sum + one.t.length + 1, -1);
            const left = line.words.length - 1 - i;
            if ((letters >= 11 || held.length >= 3) && left !== 1 || left === 0) {
                out.push(held);
                held = [];
            }
        });
        return out;
    }

    // What there is of a line: its phrases one after another in the middle, or
    // its rows one under another.
    function passes(line) {
        const across = root.across - 130;
        if (line.timed) {
            const own = root.phrases(line);
            return own.map((words, i) => {
                const placed = root.set(words, { size: 116, width: Math.min(840, across), rows: 1 });
                return { text: words.map(word => word.t).join(" "), size: placed.size, w: placed.width, y: 0,
                         s: words[0].s, e: i + 1 < own.length ? own[i + 1][0].s : line.out, side: (line.n + i) % 2 ? -1 : 1 };
            });
        }
        const placed = root.set(line.words, { size: 88, width: Math.min(820, across), rows: 3,
                                              height: root.down * 0.9, step: 1.16 });
        return placed.widths.map((w, row) => {
            const words = placed.words.filter(word => word.row === row);
            return { text: words.map(word => word.t).join(" "), size: placed.size, w: w, y: words[0].y,
                     s: line.s + row * 0.07, e: line.out, side: row % 2 ? -1 : 1 };
        });
    }

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            after: 0.32

            Repeater {
                model: row.line ? root.passes(row.line) : []

                delegate: Item {
                    id: pass

                    required property var modelData

                    readonly property real since: (root.now - modelData.s) / root.pace
                    readonly property real going: Singing.clamp((root.now - modelData.e) / root.pace / 0.32)
                    readonly property real life: Singing.clamp((root.now - modelData.s) / 1.6, 0, 3)
                    readonly property real yet: 1 - Singing.clamp(since / 0.62)

                    // How fast it goes, which is how long its streak is.
                    readonly property real speed: modelData.side * (330 * 4 * Math.pow(yet, 3) / 0.62
                                                                    + (going > 0 ? 380 * 3 * going * going / 0.32 : 0))
                    readonly property real smear: Math.abs(speed) > 60
                                                  ? Singing.clamp(Math.abs(speed) / 2100) * 130 * Math.sign(speed) : 0
                    readonly property real room: 150

                    visible: since > 0 && opacity > 0.003
                    opacity: Singing.clamp(since / 0.22) * (1 - Singing.clamp(going * 1.15))
                    x: root.across / 2 + modelData.side * (330 * Math.pow(yet, 4) - life * 20 + 20 - 380 * Singing.in3(going))
                    y: root.down / 2 + modelData.y

                    Item {
                        x: -width / 2
                        y: -height / 2
                        width: pass.modelData.w + pass.room * 2
                        height: pass.modelData.size * 1.7

                        // White on black for the glass to colour; drawn once,
                        // for it does not change.
                        layer.enabled: root.shaders
                        layer.smooth: true
                        layer.textureSize: Qt.size(Math.min(4096, Math.ceil(width * root.finely)), Math.ceil(height * root.finely))
                        layer.effect: ShaderEffect {
                            property var source
                            property size size: Qt.size(width, height)
                            property real smear: pass.smear / width
                            property real light: ((root.now * 0.33 + 0.15) % 1) * 1900 - 950

                            // Where this lies between the sides of the stage,
                            // which it fades towards.
                            property real across: root.across
                            property real begins: pass.x - width / 2
                            property color dim: root.dim
                            property color ink: root.ink
                            property color spark: root.spark
                            property color shade: root.words.shadowColor
                            fragmentShader: "qrc:/lw/view/word_glide.frag.qsb"
                        }

                        SungWord {
                            sung: root
                            x: parent.width / 2
                            y: parent.height / 2
                            text: pass.modelData.text
                            size: pass.modelData.size
                            color: root.shaders ? "white" : root.ink
                            shade: root.shaders ? "black" : root.words.shadowColor
                        }
                    }
                }
            }
        }
    }
}
