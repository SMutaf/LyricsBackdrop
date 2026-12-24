import QtQuick
import "singing.js" as Singing

// The line is there from the start, out of focus, and each word comes into it
// as it is sung. The words already sung ease back a little; the line that is
// over goes out of focus as the next one comes.
Sung {
    id: root

    frameWidth: 460
    frameHeight: 270
    weight: Font.Medium

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            before: 0.3
            after: 0.4

            readonly property var placed: line ? root.set(line.words, { size: 68, width: Math.min(820, root.across * 0.9),
                                                                        height: root.down * 0.86, rows: 4, step: 1.2 }) : null
            readonly property real coming: line ? Singing.out3((root.now - line.s) / root.pace / 0.35) : 0

            x: root.across / 2
            y: root.down / 2

            Repeater {
                model: row.placed ? row.placed.words : []

                delegate: SungWord {
                    required property var modelData

                    readonly property real sharp: Singing.io3((row.since(modelData) + (row.timed ? 0.06 : 0.02)) / 0.38)
                    readonly property real going: Singing.io3((row.gone() - modelData.i * 0.012) / 0.32)
                    readonly property real kept: row.timed ? 1 - 0.2 * Singing.clamp(row.over(modelData) / 0.7) : 1

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: modelData.x
                    y: modelData.y
                    opacity: row.coming * (0.32 + (kept - 0.32) * sharp) * (1 - going)
                    scale: 1.06 - 0.06 * sharp + 0.07 * going
                    blur: 9 * (1 - sharp) + 12 * going
                }
            }
        }
    }
}
