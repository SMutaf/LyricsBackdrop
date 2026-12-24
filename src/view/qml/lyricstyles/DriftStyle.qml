import QtQuick
import "singing.js" as Singing

// Words at different depths, seen by somebody who sways a little. The ones to
// come wait far off, small and out of focus; each comes forward as it is sung,
// and the line leaves past whoever is looking, with the next one behind it.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 340
    weight: Font.Bold

    readonly property real swayAcross: Math.sin(root.now * 0.52) + 0.4 * Math.sin(root.now * 1.13)
    readonly property real swayDown: Math.cos(root.now * 0.41)

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            before: 3.5
            after: 0.5
            z: -at

            readonly property var placed: line ? root.set(line.words, { size: 90, width: Math.min(820, root.across * 0.84),
                                                                        height: root.down * 0.76, rows: 4, step: 1.22,
                                                                        gap: 0.4 }) : null

            // How far the line has come into sight: not before every word of
            // the last one has left the back.
            readonly property real seen: {
                if (line === null) {
                    return 0;
                }
                const last = at > 0 ? root.lines[at - 1] : null;
                const clear = last === null ? 0 : last.timed ? last.words[last.words.length - 1].s + 0.3 : last.s + 0.5;
                return Singing.clamp((root.now - Math.max(clear, line.s - 3.5)) / 0.8);
            }

            Repeater {
                model: row.placed ? row.placed.words : []

                delegate: SungWord {
                    required property var modelData

                    readonly property int seed: row.line.n * 13 + modelData.i
                    readonly property real deep: (Singing.chance(seed) - 0.5) * 0.34
                    readonly property real since: row.since(modelData)
                    readonly property real come: Singing.clamp(Singing.spring(since, 1.25, 0.78), 0, 1.2)
                    readonly property real goes: Singing.in3((root.leaving(row.line, 0.26)
                                                              - Singing.chance(seed + 5) * 0.1) / 0.46)
                    readonly property real parts: Singing.lerp(1, 2.9, goes)
                    readonly property real slides: Singing.lerp(-0.55, deep * 1.8 + 0.12, come) * Math.min(30, modelData.size * 0.42)
                    readonly property real near: Singing.lerp(0.34, 1 + deep * 0.5, come) * (1 + 0.05 * Singing.clamp(since / 4))

                    // Spread out as it waits, but never past the edges.
                    readonly property real sideRoom: Math.max(0, root.across / 2 - modelData.w * near / 2 - 26)
                    readonly property real levelRoom: Math.max(0, root.down / 2 - modelData.size * near * 0.55 - 20)
                    // Gone before the edge would cut it.
                    readonly property real past: Math.max(Math.abs(x - root.across / 2) + modelData.w * scale / 2 - root.across / 2,
                                                          Math.abs(y - root.down / 2) + modelData.size * scale * 0.5 - root.down / 2)
                    readonly property real side: Singing.clamp(modelData.x * Singing.lerp(1.05 + deep, 1, come), -sideRoom, sideRoom)
                    readonly property real level: Singing.clamp(modelData.y * Singing.lerp(1.9, 1, come)
                                                                + (1 - come) * (Singing.chance(seed + 40) - 0.5) * root.down * 0.28,
                                                                -levelRoom, levelRoom)

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: root.across / 2 + side * parts + root.swayAcross * slides
                    y: root.down / 2 + level * parts + root.swayDown * slides * 0.7
                    scale: near + 1.6 * goes
                    opacity: goes < 1 ? Singing.lerp((row.sungNow ? 0.5 : 0.19) * row.seen, 1, Singing.clamp(come)) * (1 - goes) * (1 - Singing.clamp(past / 60)) : 0
                    // As it is seen, however large it is drawn.
                    blur: ((row.sungNow ? 1.6 : 3) * Singing.clamp(1 - come) + 11 * goes) / Math.max(0.2, scale)
                    color: row.timed && since > 0
                           ? Singing.mixed(root.accent, root.ink,
                                           (root.now - modelData.s - 0.1) / Math.max(0.45, modelData.e - modelData.s)) : root.ink
                }
            }
        }
    }
}
