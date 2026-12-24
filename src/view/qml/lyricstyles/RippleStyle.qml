import QtQuick
import "singing.js" as Singing

// The words float. Each one that comes up from below sends a ring out through
// all the others, letter by letter, and they never lie quite still.
Sung {
    id: root

    frameWidth: 520
    frameHeight: 320
    weight: Font.ExtraBold

    // How high every letter of a line rides, and how much it leans with the
    // water there.
    function ridden(row) {
        // Lower waves under smaller letters.
        const high = Math.min(1, row.placed.size / 72);
        const hard = row.timed ? 24 : 15;
        const rings = [];
        for (const word of row.placed.words) {
            const since = row.since(word) - 0.06;
            if (since > 0 && since < 2.6) {
                rings.push({ x: word.x, y: word.y, out: 560 * since, hard: hard * Math.exp(-1.75 * since) });
            }
        }
        const at = (x, y) => {
            let up = 5.5 * Math.sin(x * 0.0105 + root.now * 1.5 + y * 0.012) + 3 * Math.sin(x * 0.021 - root.now * 1.05 + 2);
            for (const ring of rings) {
                const far = Math.hypot(x - ring.x, (y - ring.y) * 1.15);
                if (far < ring.out) {
                    up -= ring.hard * Math.exp(-far / 460) * Math.sin(Math.min((ring.out - far) * 0.021, 14));
                }
            }
            return up * high;
        };
        return row.letters.map(letter => ({ y: at(letter.x, letter.y),
                                            lean: (at(letter.x + 9, letter.y) - at(letter.x - 9, letter.y)) / 18 }));
    }

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            after: 0.3

            readonly property var placed: line ? root.set(line.words, { size: 96, width: Math.min(860, root.across * 0.88),
                                                                        height: root.down * 0.8, rows: 4, step: 1.2 }) : null
            readonly property var letters: placed ? root.lettered(placed) : []
            readonly property var rides: shown && placed ? root.ridden(row) : []

            Repeater {
                model: row.letters

                delegate: SungWord {
                    required property int index
                    required property var modelData

                    readonly property var word: row.line.words[modelData.word]
                    readonly property var ride: row.rides[index]
                    readonly property real since: row.since(word) - modelData.j * 0.014
                    readonly property real sinks: Singing.io3((root.leaving(row.line, 0.3) - Singing.chance(index) * 0.1) / 0.32)

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: root.across / 2 + modelData.x
                    y: root.down / 2 + modelData.y + (ride !== undefined ? ride.y : 0)
                       + 62 * (1 - Singing.spring(since, 1.75, 0.56)) + 54 * sinks
                    rotation: ride !== undefined ? ride.lean * 46 : 0
                    opacity: Singing.clamp(since / 0.16) * (1 - sinks)
                    color: row.timed ? Singing.mixed(root.accent, root.ink,
                                                     (root.now - word.s - 0.1) / Math.max(0.4, word.e - word.s)) : root.ink
                }
            }
        }
    }
}
