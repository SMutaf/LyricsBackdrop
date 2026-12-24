import QtQuick
import "singing.js" as Singing

// One block of capitals, always as wide and as tall. The word being sung
// swells, the more the longer it is held, and the others give way to it; the
// ones to come wait squeezed thin. The next line pushes this one up and shut.
// Where the words are not timed they open one behind another, and the block
// goes on breathing.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 330
    ownFamily: "Oswald"
    weight: Font.DemiBold

    readonly property real blockWidth: Math.min(1000, root.across * 0.95)
    readonly property real blockHeight: Math.min(root.down * 0.86, root.blockWidth * 0.62)
    readonly property real between: root.blockWidth * 0.032

    // The line before the one being sung, which is on its way out.
    readonly property var last: root.current > 0 ? root.lines[root.current - 1] : null
    readonly property var plan: root.line ? root.planned(root.line) : null
    readonly property var lastPlan: root.last ? root.planned(root.last) : null

    // A line broken into the rows that are pulled least out of shape to fill
    // the block.
    function planned(line) {
        const texts = line.words.map(word => root.host.capitals(word.t));
        const widths = texts.map(text => root.wide(text));
        const ink = root.inked(texts.join(""));
        const tall = Math.max(0.1, ink.rise + ink.drop);
        let best = null;
        for (let count = 1; count <= Math.min(5, texts.length); ++count) {
            const rows = Singing.evenly(widths, 0.34, count);
            const high = root.blockHeight / rows.length * 0.88;
            let off = 0;
            for (const row of rows) {
                const own = row.reduce((sum, i) => sum + widths[i], 0.34 * (row.length - 1));
                off += Math.abs(Math.log(root.blockWidth * tall / (own * high) / 1.12));
            }
            off /= rows.length;
            if (best === null || off < best.off) {
                best = { off: off, rows: rows, size: high / tall };
            }
        }
        return { texts: texts, widths: widths, rows: best.rows.map(row => Singing.seen(row, texts)), size: best.size, tall: tall,
                 foot: (ink.rise - ink.drop) / 2 };
    }

    // How much of the block each row of a line asks for, and each word of its
    // row.
    function asked(line, plan, share, live) {
        const slow = line.timed ? 0.8 : 1.05;
        return plan.rows.map((row, r) => {
            let open = 0;
            let heat = 0;
            const words = row.map(i => {
                const word = line.words[i];
                const here = live ? Singing.clamp(Singing.spring(root.since(line, word) - (line.timed ? 0 : i * 0.03),
                                                                 1.5, 0.62), 0, 1.3) : 1;
                const hot = root.voiced(line, word, 0.5);
                const swollen = hot * Singing.clamp((word.e - word.s) / 0.55, 0.6, 1.5);
                const idle = (line.timed ? 0.1 : 0.24) * Math.sin(root.now * slow + i * 2.1 + r * 1.3);
                open = Math.max(open, Math.min(1, here));
                heat = Math.max(heat, swollen);
                return { i: i, open: Math.min(1, here), hot: hot,
                         wide: plan.widths[i] * (0.2 + 0.8 * here + 1.05 * swollen + idle * Math.min(1, here)) };
            });
            const idle = (line.timed ? 0.07 : 0.16) * Math.sin(root.now * 0.8 + r * 2.2 + line.n);
            return { n: line.n, share: share, words: words,
                     tall: share * (0.34 + 0.66 * open + 0.6 * heat + idle * open) };
        });
    }

    // Where every word of the two lines is: by line, and by its place in it.
    readonly property var block: {
        const out = {};
        const line = root.line;
        if (line === null || root.plan === null) {
            return out;
        }
        const joined = root.last !== null && root.last.rest === 0;
        const come = Singing.io3((root.now - line.s) / root.pace / 0.5);
        const shut = root.rests(line) ? Singing.io3(root.gone(line) / 0.45) : 0;
        const rows = (joined && come < 1 ? root.asked(root.last, root.lastPlan, 1 - come, false) : [])
                     .concat(root.asked(line, root.plan, joined ? Math.max(0.02, come) : 1, true));
        const all = rows.reduce((sum, row) => sum + row.tall, 0);
        const high = root.blockHeight * (joined ? 1 : come) * (1 - shut);
        if (high < 2) {
            return out;
        }

        let y = (root.down - high) / 2;
        for (const row of rows) {
            const tall = row.tall / all * high;
            const gap = Math.min(root.blockHeight * 0.03, tall * 0.22);
            const wide = root.blockWidth - root.between * (row.words.length - 1);
            const sum = row.words.reduce((one, word) => one + word.wide, 0);
            let x = (root.across - root.blockWidth) / 2;
            if (out[row.n] === undefined) {
                out[row.n] = [];
            }
            for (const word of row.words) {
                const w = word.wide / sum * wide;
                out[row.n][word.i] = { x: x + w / 2, y: y + tall / 2, w: w, h: tall - gap, hot: word.hot,
                                       lit: Singing.lerp(0.34, 1, word.open) * Singing.clamp(row.share * 2.2) };
                x += w + root.between;
            }
            y += tall;
        }
        return out;
    }

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root

            readonly property var own: line ? root.planned(line) : null
            readonly property var places: root.block[at]

            Repeater {
                model: row.own ? row.own.texts : []

                delegate: SungWord {
                    id: word

                    required property int index
                    required property string modelData

                    readonly property var place: row.places !== undefined ? row.places[index] : undefined

                    sung: root
                    text: modelData
                    size: row.own.size
                    foot: row.own.foot
                    x: place !== undefined ? place.x : 0
                    y: place !== undefined ? place.y : 0
                    opacity: place !== undefined ? place.lit : 0
                    color: place !== undefined ? Singing.mixed(root.ink, root.accent, place.hot) : root.ink
                    transform: Scale {
                        xScale: word.place !== undefined ? word.place.w / (row.own.widths[word.index] * row.own.size) : 1
                        yScale: word.place !== undefined ? word.place.h / (row.own.tall * row.own.size) : 1
                    }
                }
            }
        }
    }
}
