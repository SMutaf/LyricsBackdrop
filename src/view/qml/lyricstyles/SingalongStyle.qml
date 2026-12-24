import QtQuick
import "singing.js" as Singing

// The line being sung large, filling with colour as it is sung, and the next
// one waiting small under it until its turn comes and it rises into place. A
// line whose words are not timed fills at once.
Sung {
    id: root

    frameWidth: 500
    frameHeight: 320
    weight: Font.Bold

    // The words are given a little early everywhere, to be there when they
    // are sung. A colour running through them is watched against the voice,
    // so most of that is taken back here.
    readonly property real early: 0.09

    Repeater {
        model: 3

        delegate: SungLine {
            id: row

            sung: root
            before: 100000
            after: 0.45

            readonly property var placed: line ? root.set(line.words, { size: 64, width: Math.min(820, root.across * 0.9),
                                                                        height: root.down * 0.46, rows: 2, step: 1.14 }) : null
            readonly property var last: at > 0 ? root.lines[at - 1] : null

            // Waiting under the line before it, and up as that one goes.
            readonly property real risen: line ? Singing.io3((root.now - line.s + 0.04) / root.pace / 0.42) : 0
            readonly property real seen: last === null ? 1
                                         : Singing.out3((root.now - last.s - 0.1) / root.pace / 0.5)
            readonly property real going: Singing.io3(gone() / 0.36)

            x: root.across / 2
            y: Singing.lerp(root.down * 0.82, root.down * 0.4, risen) - 100 * going
            scale: Singing.lerp(0.5, 1, risen) * (1 - 0.3 * going)
            opacity: seen * (1 - going)

            Repeater {
                model: row.placed ? row.placed.words : []

                delegate: Item {
                    id: word

                    required property var modelData

                    // How much of it has been sung, and how long ago it was.
                    readonly property real filled: {
                        if (row.line === null) {
                            return 0;
                        }
                        const now = root.now - root.early;
                        return row.timed ? Singing.clamp((now - modelData.s) / (modelData.e - modelData.s))
                                         : Singing.out3(row.since(modelData) / 0.3);
                    }
                    readonly property real cooled: row.timed ? (root.now - root.early - modelData.e) / 0.5
                                                   : (row.since(modelData) - 0.2) / 0.7

                    x: modelData.x
                    y: modelData.y - (row.timed ? 7 * Math.sin(Math.PI * Singing.clamp((root.now - root.early - modelData.s)
                                                                 / (modelData.e - modelData.s + 0.25))) : 0)

                    SungWord {
                        sung: root
                        text: word.modelData.t
                        size: word.modelData.size
                        opacity: word.filled >= 1 ? 0 : row.timed ? 0.45 : 0.45 * (1 - word.filled)
                    }

                    // From the side it is read from.
                    Item {
                        readonly property real from: Singing.way(word.modelData.t) < 0 ? word.modelData.w + 12 - width : 0

                        visible: word.filled > 0
                        x: -word.modelData.w / 2 - 6 + from
                        y: -word.modelData.size
                        width: row.timed && word.filled < 1 ? 6 + word.modelData.w * word.filled : word.modelData.w + 12
                        height: word.modelData.size * 2
                        clip: row.timed && word.filled < 1

                        SungWord {
                            sung: root
                            text: word.modelData.t
                            size: word.modelData.size
                            x: word.modelData.w / 2 + 6 - parent.from
                            y: word.modelData.size
                            color: Singing.mixed(root.accent, root.ink, word.cooled)
                            opacity: row.timed ? 1 : word.filled
                        }
                    }
                }
            }
        }
    }
}
