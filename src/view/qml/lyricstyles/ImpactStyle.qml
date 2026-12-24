import QtQuick
import "singing.js" as Singing

// Each word thrown at the screen: it comes in huge, lands hard in the accent
// and cools to the words' colour, and whatever is there already is knocked by
// it.
Sung {
    id: root

    frameWidth: 480
    frameHeight: 340
    weight: Font.ExtraBold

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root

            readonly property var placed: line ? root.set(line.words, { size: 92, width: Math.min(880, root.across * 0.88),
                                                                        height: root.down * 0.8, rows: 4, step: 1.06 }) : null
            readonly property real going: Singing.out3(gone() / 0.3)
            readonly property real life: line ? Singing.clamp((root.now - line.s) / (Math.min(line.out, line.s + 6) - line.s)) : 0

            x: root.across / 2
            y: root.down / 2 - 26 * going
            scale: (1 + 0.03 * life) * (1 - 0.12 * going)
            rotation: line ? Math.sin(line.n * 2.1 + 0.4) * 1.0 * (1 - life * 0.6) : 0
            opacity: 1 - going

            // What the words landed after this one do to it: a push away from
            // where each of them lands, dying out.
            function knocked(word) {
                const all = row.placed ? row.placed.words : [];
                const hard = row.timed ? 15 : 6;
                let x = 0;
                let y = 0;
                for (let i = word.i + 1; i < all.length; ++i) {
                    const since = row.since(all[i]) - 0.09;
                    if (since <= 0 || since > 0.8) {
                        continue;
                    }
                    const dx = word.x - all[i].x;
                    const dy = word.y - all[i].y;
                    const far = Math.max(1, Math.hypot(dx, dy));
                    const push = hard * Math.exp(-6.5 * since) * Math.sin(20 * since) / (1 + far / 260);
                    x += dx / far * push;
                    y += dy / far * push;
                }
                return Qt.point(x, y);
            }

            Repeater {
                model: row.placed ? row.placed.words : []

                delegate: SungWord {
                    required property var modelData

                    readonly property real since: row.since(modelData)
                    readonly property point push: row.knocked(modelData)

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: modelData.x + push.x
                    y: modelData.y + push.y
                    color: Singing.mixed(root.accent, root.ink, (since - 0.12) / 0.5)
                    opacity: Singing.clamp(since / 0.09)
                    // Huge, but no larger than the stage has room for where it
                    // lands.
                    readonly property real huge: Math.min((root.across / 2 - Math.abs(modelData.x)) * 2 / modelData.w,
                                                          (root.down / 2 - Math.abs(modelData.y)) * 2 / (modelData.size * 1.1))
                    scale: 1 + Singing.clamp(huge - 1, 0.25, 1.5)
                               * (1 - Singing.spring(since, 2.9, 0.82))
                    blur: 9 * (1 - Singing.out3(since / 0.17)) + 7 * row.going
                }
            }
        }
    }
}
