import QtQuick
import "singing.js" as Singing

// The lines stand round one another as on a dial. It turns to the word being
// sung, the next line waits on the ring inside, and each one sung goes out
// past the edge.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 330
    weight: Font.Bold

    // The ring being sung, and where the middle of them all is.
    readonly property real ring: Math.min(root.across * 0.45, root.down * 0.8)
    readonly property real centre: root.down / 2 + root.ring * 0.74

    // How far the rings have moved out, one for each line that has begun.
    readonly property real turned: {
        let sum = 0;
        for (let at = root.current; at >= 0 && at > root.current - 4; --at) {
            sum += Singing.spring((root.now - root.lines[at].s) / root.pace, 1.15, 0.8) - 1;
        }
        return sum + root.current;
    }

    Repeater {
        model: 5

        delegate: SungLine {
            id: row

            sung: root
            places: 5
            behind: 2

            readonly property var placed: {
                if (line === null) {
                    return null;
                }
                // As much of the ring as can be read at once, and a little more
                // of a line it turns with; never too small to be read.
                const wide = Math.max(0.01, root.wide(line.words.map(word => word.t).join(" ")));
                return root.set(line.words, { size: root.ring * Singing.clamp((line.timed ? 2.8 : 2.34) / wide, 0.09, 0.19),
                                              width: 1e9, rows: 1 });
            }
            readonly property var letters: placed ? root.lettered(placed) : []

            readonly property real age: root.turned - at
            readonly property real out: age < 0 ? Math.pow(0.66, -age) : 1 + 0.32 * age
            readonly property real lit: (age > 0 ? Singing.clamp(1 - age * 2)
                                                 : Singing.clamp(1 + age * 0.62) * (age < -0.5 ? 0.5 : 1))
                                        * (line && root.rests(line) ? 1 - Singing.clamp(root.gone(line) / 0.5) : 1)

            // Which part of the line is at the top: most of the way to the
            // word being sung, or creeping over it, or running through one
            // too long to be read whole.
            readonly property real facing: {
                if (line === null || placed === null) {
                    return 0;
                }
                if (!line.timed) {
                    const until = line.out === Infinity ? line.s + 5 : line.out;
                    const creeps = Math.max(root.ring * 0.106, (placed.width - root.ring * 2.34) / 2);
                    return (Singing.way(line.text) || 1) * creeps * (2 * Singing.clamp((root.now - line.s) / Math.max(0.5, (until - line.s) * 0.92)) - 1);
                }
                let at = placed.words[0].x;
                for (const word of placed.words) {
                    if (root.now < word.s - 0.08) {
                        break;
                    }
                    at = Singing.lerp(at, word.x, Singing.io3((root.now - word.s + 0.08) / 0.42));
                }
                return at * 0.74;
            }

            readonly property var spots: {
                if (!visible) {
                    return [];
                }
                const sway = 0.022 * Math.sin(root.now * 0.8 + line.n * 2);
                const words = line.words.map(word => {
                    const since = timed ? row.since(word) : (root.now - line.s) / root.pace - word.i * 0.04;
                    const hot = root.voiced(line, word, 0.45);
                    return { hot: hot, been: Singing.lerp(age > -0.4 ? 0.5 : 0.8, 1, Singing.clamp(since / 0.15)),
                             lift: (13 * hot * out + (timed || since <= 0 ? 0 : 9 * Math.exp(-3.4 * since) * Math.sin(9 * since)))
                                   * root.ring / 432 };
                });
                return letters.map(letter => {
                    const turn = (letter.x - facing) / root.ring + sway;
                    if (Math.abs(turn) > 1.42) {
                        return null;
                    }
                    const word = words[letter.word];
                    const far = root.ring * (out + 0.0056 * Math.sin(root.now * 1.5 + letter.k * 0.35)) + word.lift;
                    return { x: root.across / 2 + Math.sin(turn) * far, y: root.centre - Math.cos(turn) * far, turn: turn,
                             hot: word.hot, lit: word.been * Singing.clamp((1.42 - Math.abs(turn)) / 0.3) };
                });
            }

            visible: line !== null && age > -2.6 && lit > 0.003
            opacity: lit

            Repeater {
                model: row.letters

                delegate: SungWord {
                    required property int index
                    required property var modelData

                    readonly property var spot: row.spots[index]
                    readonly property bool there: spot !== undefined && spot !== null

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: there ? spot.x : 0
                    y: there ? spot.y : 0
                    rotation: there ? spot.turn * 180 / Math.PI : 0
                    scale: row.out * (there ? 1 + 0.1 * spot.hot : 1)
                    opacity: there ? spot.lit : 0
                    color: there ? Singing.mixed(root.ink, root.accent, spot.hot) : root.ink
                }
            }
        }
    }
}
