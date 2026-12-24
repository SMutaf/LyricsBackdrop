import QtQuick
import "singing.js" as Singing

// The line that was sung is cut along its middle and drawn apart, and the next
// one grows in the opening. The two halves stay over it and under it as its
// frame.
Sung {
    id: root

    frameWidth: 560
    frameHeight: 340
    ownFamily: "Oswald"
    weight: Font.Bold

    function written(line) {
        const words = line.words.map(word => Object.assign({}, word, { t: root.host.capitals(word.t) }));
        const ink = root.inked(root.host.capitals(line.text));
        return { placed: root.set(words, { size: 118, width: Math.min(880, root.across * 0.86),
                                           height: (root.down - 50) * 0.64, rows: 3, step: 1.16 }),
                 foot: (ink.rise - ink.drop) / 2 };
    }

    readonly property var last: root.current > 0 && root.lines[root.current - 1].rest === 0 ? root.lines[root.current - 1] : null
    readonly property var lastWritten: root.last ? root.written(root.last) : null
    readonly property var own: root.line ? root.written(root.line) : null
    readonly property real shut: root.line && root.rests(root.line) ? Singing.io3(root.gone(root.line) / 0.5) : 0

    // How far each row has opened, and how far all of them have.
    readonly property var opened: {
        const out = [];
        for (const word of root.own ? root.own.placed.words : []) {
            if (word.row === out.length) {
                const since = root.line.timed ? (root.now - word.s) / root.pace : (root.now - root.line.s) / root.pace - word.row * 0.1;
                out.push(Singing.clamp(Singing.spring(since, 1.6, 0.72), 0, 1.2));
            }
        }
        return out;
    }
    readonly property real opening: root.own ? root.opened.reduce((sum, one) => sum + one, 0) * root.own.placed.step
                                               * (1 - root.shut) : 0

    // How long it has stood there, in all it takes to go on opening.
    readonly property real stood: root.line ? Singing.clamp((root.now - root.line.s) / 5) : 0

    // How far the cut has gone through the line before it.
    readonly property real cut: root.line ? Singing.io3((root.now - root.line.s) / root.pace / 0.4) : 0

    // The halves of the line before it. The cut goes through its middle row,
    // or, between two, eats half of each; the rows further out are gone by
    // then.
    Repeater {
        model: [-1, 1]

        delegate: Item {
            id: half

            required property int modelData

            readonly property var placed: root.lastWritten ? root.lastWritten.placed : null
            readonly property real from: placed && placed.rows % 2 === 0 ? 0.5 * (1 - root.cut) : 0

            visible: root.last !== null && opacity > 0.003
            clip: true
            width: root.across
            height: root.down
            y: root.down / 2 + modelData * (root.opening / 2 + (6 * (1 - root.shut) + 16 * root.stood) * root.cut)
               - (modelData < 0 ? height : 0)
            opacity: root.line ? Singing.lerp(1, 0.4, root.cut) * (1 - root.shut) : 0

            Repeater {
                model: half.placed ? half.placed.words : []

                delegate: SungWord {
                    required property var modelData

                    // How many rows out from the cut its own is.
                    readonly property real out: Math.floor(Math.abs(modelData.row - (half.placed.rows - 1) / 2))
                    readonly property bool mine: (modelData.row - (half.placed.rows - 1) / 2) * half.modelData >= 0

                    sung: root
                    text: modelData.t
                    size: modelData.size
                    foot: root.lastWritten.foot
                    x: root.across / 2 + modelData.x + half.modelData * (10 * root.cut + 18 * root.stood)
                    y: (half.modelData < 0 ? half.height : 0) + half.modelData * (out + half.from) * half.placed.step
                    opacity: !mine ? 0 : out > 0 ? 1 - root.cut : 1
                }
            }
        }
    }

    Repeater {
        model: root.own ? root.own.placed.words : []

        delegate: SungWord {
            id: word

            required property var modelData

            readonly property real since: root.line ? root.since(root.line, modelData) : 0
            readonly property real hot: root.line ? root.voiced(root.line, modelData, 0.45) : 0
            readonly property real tall: Math.max(0.001, Math.min(root.opened[modelData.row],
                                                                  Singing.clamp(Singing.spring(since, 2.2, 0.6), 0, 1.3)))

            sung: root
            text: modelData.t
            size: modelData.size
            foot: root.own.foot
            x: root.across / 2 + modelData.x
            y: {
                let over = 0;
                for (let r = 0; r < modelData.row; ++r) {
                    over += root.opened[r];
                }
                return root.down / 2 - root.opening / 2 + (over + root.opened[modelData.row] / 2) * root.own.placed.step * (1 - root.shut);
            }
            opacity: Singing.clamp(since / 0.08) * (1 - root.shut)
            color: Singing.mixed(root.ink, root.accent, hot)
            transform: Scale {
                xScale: 1 + 0.05 * word.hot
                yScale: word.tall * (1 + 0.1 * word.hot + 0.035 * Math.sin(root.now * 1.3 + word.modelData.i * 0.9)) * (1 - root.shut)
            }
        }
    }
}
