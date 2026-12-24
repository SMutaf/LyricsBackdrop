import QtQuick
import "singing.js" as Singing

// The whole song on one ribbon, running through the picture in slow waves,
// with what is being sung in the middle. A line that is not timed glides in
// whole and creeps on while it lasts, or runs through where it is too long to
// be read whole.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 330
    weight: Font.Bold

    // How high the waves go.
    readonly property real high: Math.min(1.2, (root.down / 2 - 66) / 102)

    // Which way it runs: to the left, or the other way for a song that is read
    // from the right.
    readonly property int runs: root.lines.reduce((sum, line) => sum + Singing.way(line.text), 0) < 0 ? -1 : 1

    // How much of the ribbon can be read at once.
    readonly property real view: root.across * 0.74

    // Where on the ribbon each line begins, and its type size.
    readonly property var laid: {
        void root.typed;
        const out = [];
        let x = 0;
        for (const line of root.lines) {
            const wide = Math.max(0.01, root.wide(line.words.map(word => word.t).join(" ")));
            const size = line.timed ? 76 : Singing.clamp(root.view / wide, 34, 66);
            out.push({ x: x, size: size, wide: wide * size });
            x += wide * size + (line.timed ? 98 : root.across * 0.46);
        }
        return out;
    }

    // Where along the ribbon the middle of the picture is while a line is
    // sung: with its words, or creeping over it.
    function along(at, time) {
        const line = root.lines[at];
        const laid = root.laid[at];
        if (!line.timed) {
            const until = line.out === Infinity ? line.s + 5 : line.out;
            const creeps = Math.max(24, (laid.wide - root.view) / 2);
            return laid.x + laid.wide / 2
                   + creeps * (2 * Singing.clamp((time - line.s) / Math.max(0.5, (until - line.s) * 0.92)) - 1);
        }

        const i = Math.max(0, Singing.wordAt(line, time));
        const word = line.words[i];
        const until = words => root.wide(words.map(one => one.t).join(" ")) * laid.size;
        const from = laid.x + (i > 0 ? until(line.words.slice(0, i)) + root.wide(" ") * laid.size : 0);
        if (i + 1 < line.words.length) {
            const to = laid.x + until(line.words.slice(0, i + 1)) + root.wide(" ") * laid.size;
            return Singing.lerp(from, to, Singing.clamp((time - word.s) / Math.max(0.05, line.words[i + 1].s - word.s)));
        }
        // Straight on into the next line where that follows at once.
        const on = at + 1 < root.lines.length && root.lines[at + 1].timed && line.rest === 0;
        return Singing.lerp(from, on ? root.laid[at + 1].x : laid.x + laid.wide,
                            Singing.clamp((time - word.s) / Math.max(0.05, (on ? line.next : word.e) - word.s)));
    }
    function middleAt(time) {
        let at = Math.max(0, root.current);
        while (at > 0 && root.lines[at].s > time) {
            --at;
        }
        // The next glides in a little before it is sung, but for one that
        // simply goes on from this.
        const glides = one => one > 0 && !(root.lines[one].timed && root.lines[one - 1].timed && root.lines[one - 1].rest === 0);
        const early = one => root.lines[one - 1].rest > 0.7 ? 0.55 : 0.12;
        if (at + 1 < root.lines.length && time > root.lines[at + 1].s - (glides(at + 1) ? early(at + 1) : 0)) {
            ++at;
        }
        const here = root.along(at, time);
        if (at === 0) {
            return here - root.across * 0.94 * (1 - Singing.out3((time - root.lines[0].s + 0.7) / 0.8 / root.pace));
        }
        return glides(at) ? Singing.lerp(root.along(at - 1, root.lines[at].s), here,
                                         Singing.io3((time - root.lines[at].s + early(at)) / 0.72 / root.pace)) : here;
    }

    // Words come at any rate, and the ribbon runs evenly.
    readonly property real middle: {
        if (root.lines.length === 0) {
            return 0;
        }
        let sum = 0;
        for (let i = -4; i <= 4; ++i) {
            sum += root.middleAt(root.now + i * (root.line !== null && root.line.timed ? 0.05 : 0.012));
        }
        return sum / 9;
    }

    // How high it is so far from the middle, how near, and how it slopes.
    function wave(far) {
        return root.high * (82 * Math.sin(far * 0.0058 - root.now * 0.62) + 20 * Math.sin(far * 0.0127 + root.now * 0.47));
    }
    function near(far) {
        return 1 + 0.17 * Math.cos(far * 0.0058 - root.now * 0.62 + 0.5);
    }
    function slope(far) {
        return Math.atan((root.wave(far + 5) - root.wave(far - 5)) / 10);
    }

    // How far across the picture a letter so far along the ribbon is: less
    // where the ribbon is steep, more where it is near.
    readonly property int reach: Math.ceil(root.across * 0.075)
    readonly property var over: {
        const right = [0];
        const left = [0];
        const step = far => 10 * root.near(far) * Math.cos(root.slope(far));
        for (let i = 1; i <= root.reach; ++i) {
            right.push(right[i - 1] + step(i * 10 - 5));
            left.push(left[i - 1] - step(5 - i * 10));
        }
        return { right: right, left: left };
    }
    function acrossAt(far) {
        const side = far < 0 ? root.over.left : root.over.right;
        const at = Math.min(root.reach - 1.001, Math.abs(far) / 10);
        const whole = Math.floor(at);
        return Singing.lerp(side[whole], side[whole + 1], at - whole);
    }

    Repeater {
        model: 9

        delegate: SungLine {
            id: row

            sung: root
            places: 9
            behind: 4

            readonly property var laid: line ? root.laid[at] : null
            readonly property var letters: laid ? root.lettered(root.set(line.words, { size: laid.size, width: 1e9, rows: 1 })) : []
            readonly property real start: laid ? laid.x + laid.wide / 2 - root.middle : 1e9

            // In sight from a few seconds before the song's first line.
            readonly property real seen: root.lines.length > 0 ? Singing.clamp(root.now - root.lines[0].s + 3) : 0
            readonly property var spots: {
                if (!visible) {
                    return [];
                }
                return letters.map(letter => {
                    const far = root.runs * start + letter.x;
                    if (Math.abs(far) > root.across * 0.72) {
                        return null;
                    }
                    const word = line.words[letter.word];
                    const x = root.acrossAt(far);
                    const hot = root.voiced(line, word, 0.4);
                    const come = timed ? Singing.lerp(0.4, 1, Singing.clamp((root.now - word.s) / 0.12))
                                       : Singing.lerp(0.25, 1, Singing.clamp((root.now - line.s + 0.2) / 0.4));
                    return { x: root.across / 2 + x, y: root.down / 2 + root.wave(far) - 9 * hot, turn: root.slope(far),
                             by: root.near(far) * (1 + 0.13 * hot), hot: hot,
                             lit: come * seen * Singing.clamp((root.across / 2 - Math.abs(x) - letter.size * 0.62) / (root.across * (timed ? 0.12 : 0.05))) };
                });
            }

            visible: laid !== null && Math.abs(start) < laid.wide / 2 + root.across * 0.72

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
                    scale: there ? spot.by : 1
                    opacity: there ? spot.lit : 0
                    color: there ? Singing.mixed(root.ink, root.accent, spot.hot) : root.ink
                }
            }
        }
    }
}
