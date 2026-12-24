import QtQuick
import "singing.js" as Singing

// What is being sung is as large as it can be. The next grows out from under
// it and pushes it up and back, half as large each time. Timed words come a
// few at a time, and a line that is not timed whole.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 360
    ownFamily: "Oswald"
    weight: Font.Bold

    // How high the newest may be, and how much smaller each is than the one
    // after it.
    readonly property real room: root.down * 0.45
    readonly property real less: 0.54

    // The song in turns: a few words, never one short one by itself, or a
    // line.
    readonly property var turns: {
        const list = [];
        for (const line of root.lines) {
            if (!line.timed) {
                list.push({ s: line.s, line: line.n, words: line.words });
                continue;
            }
            let held = [];
            let letters = 0;
            line.words.forEach((word, i) => {
                held.push(word);
                letters += word.t.length;
                if (letters >= 5 || i === line.words.length - 1) {
                    list.push({ s: held[0].s, line: line.n, words: held });
                    held = [];
                    letters = 0;
                }
            });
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

    function pushed(turn) {
        return Singing.spring((root.now - turn.s) / root.pace, 1.6, 0.86);
    }

    // How many times it has been pushed back: less than none while it grows.
    function aged(at) {
        let age = root.pushed(root.turns[at]) - 1;
        for (let i = at + 1; i <= root.turned && age < 6; ++i) {
            age += root.pushed(root.turns[i]);
        }
        return age;
    }

    // Where the largest stands. The first after a pause has nothing over it
    // yet, and is in the middle.
    readonly property real floor: {
        let first = root.turned;
        while (first > 0 && (root.turns[first - 1].line === root.turns[first].line
                             || root.lines[root.turns[first - 1].line].rest < 0.8)) {
            --first;
            if (root.turned - first > 4) {
                break;
            }
        }
        const over = first >= 0 && first < root.turned ? root.pushed(root.turns[first + 1]) : 0;
        return root.down * Singing.lerp(0.69, 0.87, Singing.clamp(over));
    }

    // The words of a turn in rows, at a size of one, and how large they are
    // when they are the newest.
    function planned(turn) {
        const whole = !root.lines[turn.line].timed;
        const words = turn.words.map(word => Object.assign({}, word, { t: root.host.capitals(word.t) }));
        const ink = root.inked(root.host.capitals(root.lines[turn.line].text));
        const tall = Math.max(0.1, ink.rise + ink.drop);
        const widths = words.map(word => root.wide(word.t));
        const space = root.wide(" ");
        const all = widths.reduce((sum, w) => sum + w + space, -space);
        const rows = Singing.evenly(widths, space, !whole || all < 9 ? 1 : all < 24 ? 2 : 3);
        const stood = rows.map(row => Singing.stood(row, words.map(word => word.t), widths, space));
        const step = tall * 1.13;
        const size = Math.min(root.room / (rows.length * step),
                              root.across * 0.92 / Math.max(...stood.map(row => row.across)));
        const out = [];
        rows.forEach((row, r) => {
            for (const i of row) {
                out.push(Object.assign({}, words[i], { x: stood[r].at[i] * size, row: r,
                                                       y: ((r - rows.length + 1) * step - tall / 2) * size }));
            }
        });
        return { words: out, size: size, high: rows.length * step * size, foot: (ink.rise - ink.drop) / 2 };
    }

    Repeater {
        model: 7

        delegate: Item {
            id: turn

            required property int index

            readonly property int here: root.turned - 6 + (((index - root.turned + 6) % 7) + 7) % 7
            readonly property var what: here >= 0 && here < root.turns.length ? root.turns[here] : null
            readonly property var line: what ? root.lines[what.line] : null
            readonly property var plan: what ? root.planned(what) : null
            readonly property real rested: line && root.rests(line) ? Singing.io3(root.gone(line) / 0.6) : 0
            readonly property real since: what ? (root.now - what.s) / root.pace : 0
            readonly property real age: what && here <= root.turned
                                        ? root.aged(here) + rested * 1.4 + 0.05 * Math.sin(since * 0.9) * Singing.clamp(since) : 9

            // A turn that was held by the width of the stage and not by its
            // height gets smaller more slowly than its place does.
            readonly property real held: plan ? Singing.clamp(plan.high / root.room, 0.05, 1) : 1
            readonly property real by: age < 0 ? 1 + age : Math.min(Math.pow(root.less, age) / held,
                                                                    Math.pow(root.less, age * 0.62))

            visible: age < 5.4 && opacity > 0.003
            x: root.across / 2
            y: root.floor - root.room * (1 - Math.pow(root.less, Math.max(0, age))) / (1 - root.less) - root.down * 0.018 * Singing.clamp(age)
            scale: by
            opacity: Singing.clamp(since / 0.12) * Singing.clamp(1.15 - age * 0.23) * (1 - rested)
                     * (age < 0.5 ? 1 : Singing.clamp((y - (plan ? plan.high * by : 0) - 4) / 30))

            Repeater {
                model: turn.plan ? turn.plan.words : []

                delegate: SungWord {
                    required property var modelData

                    sung: root
                    text: modelData.t
                    size: turn.plan.size
                    foot: turn.plan.foot
                    x: modelData.x
                    y: modelData.y
                    opacity: Singing.clamp((turn.line && turn.line.timed ? (root.now - modelData.s) / root.pace
                                                            : turn.since - modelData.row * 0.08) / 0.12)
                    color: Singing.mixed(root.ink, root.accent, root.voiced(turn.line, modelData, 0.35))
                }
            }
        }
    }
}
