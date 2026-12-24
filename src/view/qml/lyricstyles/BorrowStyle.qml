import QtQuick
import "singing.js" as Singing

// Each line is made of the letters of the one before it. That one goes up out
// of the way, smaller, and as the words come the letters they need are pulled
// out of it and fly to their new places; a letter it had none of grows where
// it is wanted, and what nobody needed falls.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 340
    weight: Font.Bold

    // How much smaller a line is when it has gone up.
    readonly property real less: 0.46

    function written(line) {
        const placed = root.set(line.words, { size: 84, width: Math.min(840, root.across * 0.88),
                                              height: root.down * 0.52, rows: 4, step: 1.16 });
        return { letters: root.lettered(placed), height: placed.height };
    }

    // For every letter of a line, which of the line before it becomes it, or
    // none: the nearest of the same that no other has taken.
    function taken(before, line) {
        const free = before.letters.map(letter => ({ t: letter.t.toLowerCase(), x: letter.x, y: letter.y, used: false }));
        return line.letters.map(letter => {
            const wanted = letter.t.toLowerCase();
            let best = -1;
            let nearest = Infinity;
            free.forEach((one, i) => {
                if (one.used || one.t !== wanted) {
                    return;
                }
                const far = Math.hypot(one.x - letter.x, one.y - letter.y);
                if (far < nearest) {
                    nearest = far;
                    best = i;
                }
            });
            if (best >= 0) {
                free[best].used = true;
            }
            return best;
        });
    }

    // Where a letter of a line stands, the line `gone` of its way up.
    function standing(own, letter, gone) {
        const by = Singing.lerp(1, root.less, gone);
        const middle = Singing.lerp(root.down * 0.56, root.down * 0.035 + own.height * root.less / 2, gone);
        return { x: root.across / 2 + letter.x * by + Math.sin(root.now * 1.1 + letter.k) * 1.6,
                 y: middle + letter.y * by + Math.sin(root.now * 1.4 + letter.k * 1.7) * 2.2, by: by,
                 lit: Singing.lerp(1, 0.5, gone) };
    }

    // How long ago a letter set off for its place in a line.
    function off(line, letter) {
        return root.since(line, line.words[letter.word]) - letter.j * 0.02 - (line.timed ? 0 : letter.word * 0.035);
    }

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            after: 100000

            readonly property var lastLine: at > 0 ? root.lines[at - 1] : null
            readonly property var nextLine: at >= 0 && at + 1 < root.lines.length ? root.lines[at + 1] : null
            readonly property var own: line ? root.written(line) : null
            readonly property var last: lastLine ? root.written(lastLine) : null
            readonly property var next: nextLine ? root.written(nextLine) : null

            // What its letters were, and what they are to be.
            readonly property var were: own && last ? root.taken(last, own) : []
            readonly property var become: {
                const out = [];
                if (own && next) {
                    root.taken(own, next).forEach((from, to) => {
                        if (from >= 0) {
                            out[from] = next.letters[to];
                        }
                    });
                }
                return out;
            }

            readonly property real gone: line ? Singing.io3(root.gone(line) / 0.5) : 0
            readonly property real lastGone: lastLine ? Singing.io3(root.gone(lastLine) / 0.5) : 0

            // How long the line after it has been whole.
            readonly property real over: nextLine && root.now >= nextLine.s
                                         ? root.off(nextLine, next.letters[next.letters.length - 1]) - 0.5 : -1

            Repeater {
                model: row.shown && row.own ? row.own.letters : []

                delegate: SungWord {
                    id: letter

                    required property int index
                    required property var modelData

                    readonly property real since: root.off(row.line, modelData)
                    readonly property var from: row.were[index] >= 0 ? row.last.letters[row.were[index]] : null
                    readonly property var to: row.become[index]
                    readonly property bool lent: to !== undefined && root.off(row.nextLine, to) >= 0
                    readonly property real falls: to === undefined
                                                  ? Singing.clamp((row.over - Singing.chance(index) * 0.4) / 0.5) : 0

                    readonly property var home: root.standing(row.own, modelData, row.gone)
                    readonly property var began: from ? root.standing(row.last, from, row.lastGone) : home
                    readonly property real way: from ? Singing.io3(since / 0.56) : 1
                    readonly property real sideways: home.x - began.x
                    readonly property real downwards: home.y - began.y
                    readonly property real bend: Math.sin(Math.PI * way) * 128 * (Singing.chance(index + 9) - 0.5)
                                                 / Math.max(1, Math.hypot(sideways, downwards))
                    readonly property real grown: from ? 1 : Singing.spring(since - 0.2, 2.4, 0.58)
                    readonly property real landed: since - 0.5

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: Singing.lerp(began.x, home.x, way) - downwards * bend
                    y: Singing.lerp(began.y, home.y, way) + sideways * bend * 0.5 + 40 * falls * falls
                    rotation: (Math.sin(Math.PI * way) * (Singing.chance(index) - 0.5) * 0.9
                               + falls * (Singing.chance(index + 5) - 0.5)) * 180 / Math.PI
                    scale: grown * Singing.lerp(from ? began.by * from.size / modelData.size : 1, home.by, way)
                           * (!from ? 1 : 1 + 0.13 * (landed > 0 ? Math.exp(-7 * landed) * Math.cos(16 * landed) : way))
                    opacity: since <= 0 || lent ? 0
                             : (from ? Singing.lerp(began.lit, home.lit, Singing.clamp(since / 0.12))
                                     : Singing.clamp(grown * 2) * home.lit) * (1 - falls)
                    color: from ? Singing.mixed(root.accent, root.ink, landed / 0.4) : root.ink
                }
            }
        }
    }
}
