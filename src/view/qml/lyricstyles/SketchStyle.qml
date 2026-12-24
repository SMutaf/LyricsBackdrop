import QtQuick
import "singing.js" as Singing

// The line by itself in the middle, each word rising into its place and out of
// a blur as it is sung. The one being sung has the accent, which leaves it once
// it is over.
Sung {
    id: root

    frameWidth: 460
    frameHeight: 260

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            after: 0.3

            readonly property var placed: line ? root.set(line.words, { size: 84, width: Math.min(860, root.across * 0.9),
                                                                        height: root.down * 0.8, rows: 3, step: 1.18 }) : null
            readonly property real going: Singing.out3(gone() / 0.25)

            x: root.across / 2
            y: root.down / 2 - 10 * going
            opacity: 1 - going

            Repeater {
                model: row.placed ? row.placed.words : []

                delegate: SungWord {
                    required property var modelData

                    readonly property real since: row.since(modelData)

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: modelData.x
                    y: modelData.y + modelData.size * 0.36 * (1 - Singing.spring(since, 2.6, 0.7))
                    color: row.timed ? Singing.mixed(root.accent, root.ink, row.over(modelData) / 0.35) : root.ink
                    opacity: Singing.clamp(since / 0.14)
                    blur: 5 * (1 - Singing.out3(since / 0.2))
                }
            }
        }
    }
}
