import QtQuick
import "singing.js" as Singing

// The words to come hang under the line, each by its first letter. When one is
// sung it swings up into its place, and goes on giving a little there. The
// words of a line that is not timed swing up one behind another.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 380
    weight: Font.ExtraBold

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            before: 0.1
            after: 0.4

            readonly property var placed: line ? root.set(line.words, { size: 88, width: Math.min(800, root.across * 0.84),
                                                                        height: root.down * 0.6, rows: 4, step: 1.16 }) : null

            // The first word of each row.
            readonly property var firsts: placed ? placed.words.filter((word, i) => i === 0 || word.row !== placed.words[i - 1].row) : []
            readonly property real going: Singing.io3((line ? root.leaving(line, 0.36) : 1) / 0.36)

            function came(word) {
                return word !== undefined ? row.since(word) - (row.timed ? 0 : word.i * 0.045) : 0;
            }

            // Where the first row is. The one being sung is kept over the
            // middle, with room under it for what hangs there, and the whole
            // settles in the middle once it is all in.
            readonly property real from: {
                if (placed === null || !shown) {
                    return 0;
                }
                let lead = 0;
                for (let r = 1; r < firsts.length; ++r) {
                    lead += placed.step * Singing.io3((came(firsts[r]) + 0.22) / 0.42);
                }
                const high = root.down * 0.17;
                const hung = Math.max(high, root.down * 0.38 - lead) - Math.max(0, high + lead - root.down * 0.585);
                const whole = came(placed.words[placed.words.length - 1]);
                return Singing.lerp(hung, (root.down - placed.height + placed.step) / 2, Singing.io3((whole + 0.1) / 0.7))
                       - root.down * 0.11 * going;
            }

            Repeater {
                model: row.placed ? row.placed.words : []

                delegate: SungWord {
                    id: word

                    required property var modelData

                    readonly property real since: row.came(modelData)
                    readonly property var first: row.firsts[modelData.row]
                    readonly property real there: Singing.out3(((modelData.row > 0 ? row.came(first) + (row.timed ? 0.3 : 0.1)
                                                                                   : (row.line ? root.now - row.line.s : 0) / root.pace + 0.08)
                                                                - (first ? modelData.i - first.i : 0) * 0.05) / 0.35)
                    readonly property real up: since > 0 ? Singing.spring(since, 1.75, 0.54) : 0
                    readonly property real turn: Singing.lerp(1.42 + 0.06 * Math.sin(root.now * 1.7 + modelData.i * 1.3),
                                                              0.017 * Math.sin(root.now * 1.35 + modelData.i * 1.1), up)
                    readonly property real level: row.from + modelData.row * row.placed.step

                    // As large as there is room for under where it hangs.
                    readonly property real small: Singing.clamp((root.down - level - 16) / modelData.w, 0.1, 0.6)
                    readonly property real by: Singing.lerp(small, 1, Singing.clamp(up))

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: root.across / 2 + modelData.x - modelData.w / 2 + Math.cos(turn) * modelData.w / 2 * by
                    y: level + Math.sin(turn) * modelData.w / 2 * by
                       + (since > 0.1 ? 3 * Math.exp(-5 * (since - 0.1)) * Math.sin(20 * since) : 0)
                    rotation: turn * 180 / Math.PI
                    scale: by
                    opacity: Singing.lerp(0.42, 1, Singing.clamp(up * 1.6)) * there * (1 - row.going)
                    color: Singing.mixed(root.ink, root.accent, root.voiced(row.line, modelData, 0.4))
                }
            }
        }
    }
}
