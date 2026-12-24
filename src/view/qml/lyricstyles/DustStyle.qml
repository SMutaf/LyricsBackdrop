import QtQuick
import lw.view
import "singing.js" as Singing

// A few thousand motes adrift that gather into each word as it is sung and
// scatter again when the line is over. Before the song begins and while the
// singing rests they are the album cover.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 400
    ownFamily: "Archivo Black"
    weight: Font.Normal

    // The line being sung and those either side of it, set, for the motes and
    // for the letters under them alike.
    readonly property var near: {
        const list = [];
        for (let n = root.current - 1; n <= root.current + 1; ++n) {
            const line = root.lines[n];
            if (line === undefined) {
                continue;
            }
            const placed = root.set(line.words, { size: 104, width: Math.min(840, root.across * 0.9),
                                                  height: root.down * 0.8, rows: 4, step: 1.06 });
            list.push({ line: n, out: line.out, size: placed.size,
                        words: placed.words.map(word => Object.assign(word, {
                            comes: line.timed ? word.s : line.s + word.i * Math.min(0.045, 0.22 / line.words.length)
                        })) });
        }
        return list;
    }

    // How much of the cover there is.
    readonly property real coverShown: {
        const first = root.lines[0];
        if (first === undefined) {
            return 0;
        }
        if (root.line === null) {
            return Singing.out3((root.now - 0.1) / 0.9) * (1 - Singing.io3((root.now - first.s + 0.35) / 0.5));
        }
        if (root.line.next === Infinity || root.line.rest >= 2.5) {
            return Singing.io3((root.now - root.line.out - 0.1) / 0.9)
                   * (1 - Singing.io3((root.now - root.line.next + 0.4) / 0.6));
        }
        return 0;
    }

    // The letters themselves, faint, so that the words can be read before the
    // last mote is in its place; all there is where motes cannot be drawn.
    Repeater {
        model: root.near

        delegate: Item {
            id: row

            required property var modelData

            readonly property real going: Singing.out3((root.now - modelData.out) / root.pace / 0.4)

            visible: going < 1
            opacity: 1 - going
            x: root.across / 2
            y: root.down / 2

            Repeater {
                model: row.modelData.words

                delegate: SungWord {
                    required property var modelData

                    readonly property real since: (root.now - modelData.comes) / root.pace

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    x: modelData.x
                    y: modelData.y
                    opacity: root.shaders ? 0.55 * Singing.io3((since - 0.22) / 0.4) : Singing.out3(since / 0.3)
                }
            }
        }
    }

    WordDust {
        anchors.fill: parent
        visible: root.shaders
        now: root.now
        pace: root.pace
        lines: root.near
        family: root.family
        weight: root.weight
        color: root.ink
        cover: root.host ? root.host.cover : ""
        coverShown: root.coverShown
        coverSide: Math.min(320, root.down * 0.78, root.across * 0.8)
    }
}
