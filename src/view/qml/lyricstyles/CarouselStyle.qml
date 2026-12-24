import QtQuick
import "singing.js" as Singing

// Each line written round a drum that turns to bring the word being sung to
// the front, with the line before and the line after on the drums above and
// below it. A line whose words are not timed turns into view whole.
Sung {
    id: root

    frameWidth: 640
    frameHeight: 380
    weight: Font.ExtraBold

    // How far it is from the drum's middle to its side, and from the eye to
    // the drum.
    readonly property real reach: Math.min(500, root.across / 2 - 34)
    readonly property real far: 1500

    // Which line is level with the eye.
    readonly property real level: root.line === null ? 0
                                  : root.current - 1 + Singing.spring((root.now - root.line.s) / root.pace, 1.7, 0.8)

    // Every letter of a line, with where along it its middle is. A line shown
    // whole goes on two rows where one would be too small to read, each from
    // its own middle.
    function lettered(line) {
        void root.family;
        const type = 74;
        const out = { letters: [], middles: [], width: 0, type: type, rows: 1 };
        const wide = line.words.map(word => root.wide(word.t) * type);
        const across = (from, to) => wide.slice(from, to).reduce((sum, w) => sum + w + 26, -26);

        let second = wide.length;
        out.width = across(0, wide.length);
        if (!line.timed && out.width > root.reach * 3.2) {
            for (let i = 1; i < wide.length; ++i) {
                const longer = Math.max(across(0, i), across(i, wide.length));
                if (longer < out.width) {
                    out.width = longer;
                    out.rows = 2;
                    second = i;
                }
            }
        }

        const texts = line.words.map(word => word.t);
        const places = texts.map((text, i) => i);
        const stood = [places.slice(0, second), places.slice(second)].map(row => Singing.stood(row, texts, wide, 26).at);
        line.words.forEach((word, i) => {
            const row = i < second ? 0 : 1;
            const x = stood[row][i] - wide[i] / 2;
            let before = 0;
            let text = "";
            for (const letter of Singing.pieces(word.t)) {
                text += letter;
                const after = root.wide(text) * type;
                out.letters.push({ t: letter, x: x + (before + after) / 2, word: i, row: row });
                before = after;
            }
            out.middles.push(stood[row][i]);
        });
        return out;
    }

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            before: 100000
            after: 100000

            readonly property var ring: line ? root.lettered(line) : null

            // As much of the drum as a whole line may take up, for one that is
            // read whole.
            readonly property real fit: ring === null || timed ? 1 : Math.min(1, root.reach * 1.75 / ring.width)
            readonly property int word: line && timed && sungNow ? Singing.wordAt(line, root.now) : -1
            readonly property real off: at - root.level
            readonly property real lit: line ? Singing.out3((root.now - line.s) / root.pace / 0.3) : 0

            // The place on the line that faces the eye.
            readonly property real facing: {
                if (ring === null || line === null) {
                    return 0;
                }
                if (!timed) {
                    return sungNow ? Math.sin(root.now * 0.6) * 10
                                     - 260 * (1 - Singing.out5((root.now - line.s + 0.1) / root.pace / 0.7)) : 0;
                }
                if (word < 0) {
                    return ring.middles[root.current > at ? ring.middles.length - 1 : 0];
                }
                return Singing.lerp(word > 0 ? ring.middles[word - 1] : ring.middles[0] - 60, ring.middles[word],
                                    Singing.spring((root.now - line.words[word].s + 0.06) / root.pace, 2, 0.85));
            }

            opacity: Singing.clamp(1.35 - Math.abs(off))
                     * (root.line !== null && root.line.next === Infinity
                        ? 1 - Singing.clamp((root.now - root.line.out) / 0.4) : 1)
            visible: shown && opacity > 0.01
            x: root.across / 2
            y: root.down / 2 + 14

            Repeater {
                model: row.ring ? row.ring.letters : []

                delegate: SungWord {
                    id: letter

                    required property var modelData

                    readonly property real angle: (modelData.x - row.facing) * row.fit / root.reach
                    readonly property real facing: Math.cos(angle)
                    readonly property real near: root.far / (root.far + root.reach * (1 - facing))
                    readonly property bool hot: row.sungNow && modelData.word === row.word

                    sung: root
                    text: modelData.t
                    size: row.ring ? row.ring.type : 74
                    color: hot ? root.accent : root.ink

                    // Only the half towards the eye.
                    visible: Math.abs(angle) < 1.5
                    x: root.reach * Math.sin(angle) * near
                    y: (row.off * 116 + (row.ring ? modelData.row - (row.ring.rows - 1) / 2 : 0) * 78 * row.fit
                        - 40 * (1 - facing)) * near
                    transform: [
                        Scale {
                            xScale: Math.max(0.03, letter.facing) * letter.near * row.fit
                            yScale: letter.near * row.fit
                        },
                        Rotation {
                            angle: Math.atan2(-40 * Math.sin(letter.angle), root.reach * Math.max(0.12, letter.facing)) * 180 / Math.PI
                        }
                    ]
                    // Gone before it is too narrow to be read.
                    opacity: Singing.clamp((letter.facing - 0.34) * 3)
                             * (!row.sungNow ? 0.34
                                : row.timed ? (hot ? 1 : modelData.word < row.word ? 0.78 : 0.5)
                                            : 0.34 + 0.66 * row.lit)
                }
            }
        }
    }
}
