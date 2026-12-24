import QtQuick
import QtQuick.Shapes
import "singing.js" as Singing

// Each word on a cloth pegged to a line as it is sung: the line dips under it,
// the cloth swings and comes to rest, and when the line of the song is over
// they are all drawn off to the side.
Sung {
    id: root

    frameWidth: 540
    frameHeight: 360
    ownFamily: "Caveat Brush"
    weight: Font.Normal

    readonly property var cloths: ["#f6ead6", root.accent, "#ffd180", "#8fc7d0", "#faf8f3", "#c4b2f0"]
    readonly property color inkOnCloth: "#181a22"
    readonly property color cord: "#efe6d2"

    // The ropes, one for each row of words.
    readonly property real apart: 166
    function hung(row) {
        return root.down / 2 - 130 + row * root.apart;
    }

    function pegged(line) {
        const how = { size: 52, width: Math.min(840, root.across * 0.88), rows: 2, gap: 0.36, pad: 0.62 };
        const one = root.set(line.words, how);
        // More than a few in one row look like washing; so few of them spread
        // out over both ropes.
        return one.rows > 1 || line.words.length < 4 ? one
               : root.set(line.words, Object.assign(how, { width: Math.min(how.width, one.width * 0.72) }));
    }

    // The line being sung and the one going.
    readonly property var near: {
        const list = [];
        for (let n = Math.max(0, root.current - 1); n <= root.current; ++n) {
            const line = root.lines[n];
            if (line === undefined) {
                continue;
            }
            // Off once its last word is sung, if there is time before the next.
            const last = line.words[line.words.length - 1];
            list.push({ line: line, placed: root.pegged(line),
                        leaves: line.timed ? Math.min(line.out, Math.max(last.e, line.out - 0.35)) : line.out });
        }
        return list;
    }

    // The words that have only just been pegged on, on either rope: the last
    // eight on each, which is as many as still swing.
    readonly property var swinging: {
        const own = root.near[root.near.length - 1];
        const list = [[], []];
        if (own !== undefined) {
            for (const word of own.placed.words) {
                const since = root.since(own.line, word);
                if (since > 0 && since < 2.2) {
                    list[word.row].push({ x: word.x, by: (own.line.timed ? 15 : 9) * Math.exp(-2.6 * since) * Math.sin(10 * since) });
                }
            }
        }
        return list.map(row => row.slice(-8));
    }

    // How far a rope has dipped at `x`: its own hang, a breath of wind, and
    // each cloth's drop as it was pegged on.
    function rope(x, row) {
        const half = root.across / 2;
        let y = root.hung(row) - 34 + 48 * (1 - Math.pow((x - half) / (half + 30), 2))
                + Math.sin(root.now * 1.1 + x * 0.006 + row) * 2;
        for (const word of root.swinging[row]) {
            y += word.by * Math.exp(-Math.pow((x - half - word.x) / 130, 2));
        }
        return y;
    }

    SungSides {
        sung: root
        opacity: root.line !== null && root.line.next === Infinity
                 ? 1 - Singing.clamp((root.now - root.line.out - 0.6) / 0.5) : 1

        Repeater {
            model: root.shaders ? 2 : 0

            delegate: ShaderEffect {
                id: string

                required property int index

                readonly property var dips: {
                    const words = root.swinging[string.index];
                    const at = i => i < words.length ? root.across / 2 + words[i].x : 0;
                    const by = i => i < words.length ? words[i].by : 0;
                    return [Qt.vector4d(at(0), at(1), at(2), at(3)), Qt.vector4d(at(4), at(5), at(6), at(7)),
                            Qt.vector4d(by(0), by(1), by(2), by(3)), Qt.vector4d(by(4), by(5), by(6), by(7))];
                }

                property real wind: root.now * 1.1 + string.index
                property real soft: 1 / root.finely
                property size size: Qt.size(width, height)
                property color colour: root.cord
                property vector4d at1: string.dips[0]
                property vector4d at2: string.dips[1]
                property vector4d dip1: string.dips[2]
                property vector4d dip2: string.dips[3]

                y: root.hung(string.index) - 34 - 30
                width: root.across
                height: 130
                fragmentShader: "qrc:/lw/view/word_rope.frag.qsb"
            }
        }

        // The same where that cannot be drawn.
        Repeater {
            model: root.shaders ? 0 : 2

            delegate: Shape {
                id: plain

                required property int index

                anchors.fill: parent

                ShapePath {
                    strokeColor: root.cord
                    strokeWidth: 2.6
                    fillColor: "transparent"
                    PathPolyline {
                        path: {
                            const points = [];
                            for (let i = 0; i <= 28; ++i) {
                                const x = root.across * i / 28;
                                points.push(Qt.point(x, root.rope(x, plain.index)));
                            }
                            return points;
                        }
                    }
                }
            }
        }

        Repeater {
            model: root.near

            delegate: Item {
                id: row

                required property var modelData

                readonly property real going: Singing.io3((root.now - modelData.leaves) / root.pace / 0.6)

                visible: going < 1

                Repeater {
                    model: row.modelData.placed.words

                    delegate: Item {
                        id: cloth

                        required property var modelData

                        readonly property real since: root.since(row.modelData.line, modelData)
                        readonly property int side: modelData.row % 2 ? 1 : -1
                        readonly property real tall: modelData.size * 1.5
                        readonly property color colour: root.cloths[(modelData.f * 5 + row.modelData.line.n) % 6]
                        readonly property real wave: Math.sin(root.now * 1.7 + modelData.f)

                        visible: since > 0
                        x: root.across / 2 + modelData.x + side * row.going * (root.across + 60)
                        y: root.rope(root.across / 2 + modelData.x, modelData.row) - 46 * (1 - Singing.out3(since / 0.2))
                        opacity: Singing.clamp(since / 0.1)
                        rotation: (0.42 * Math.exp(-1.7 * since) * Math.sin(6.4 * since + 0.5) * (modelData.f % 2 ? 1 : -1)
                                   + 0.035 * Math.sin(root.now * 1.5 + modelData.f * 1.3)
                                   + 0.16 * Math.sin(Math.PI * row.going) * side) * 180 / Math.PI
                        scale: 0.7 + 0.3 * Singing.spring(since, 2.4, 0.6)

                        Rectangle {
                            x: -cloth.modelData.w / 2 + 2
                            y: 6
                            width: cloth.modelData.w
                            height: cloth.tall
                            radius: 3
                            color: "#38000000"
                        }

                        // The cloth, its foot waving and its folds going over
                        // it; a plain one where that cannot be drawn.
                        Rectangle {
                            visible: !root.shaders
                            x: -cloth.modelData.w / 2
                            y: 3
                            width: cloth.modelData.w
                            height: cloth.tall
                            color: cloth.colour
                        }
                        ShaderEffect {
                            visible: root.shaders
                            x: -cloth.modelData.w / 2 - 4
                            y: -2
                            width: cloth.modelData.w + 8
                            height: cloth.tall + 16

                            property size size: Qt.size(width, height)
                            property color colour: cloth.colour
                            property real wave: cloth.wave
                            property real soft: 1 / root.unit
                            fragmentShader: root.shaders ? "qrc:/lw/view/word_cloth.frag.qsb" : ""
                        }

                        SungWord {
                            sung: root
                            dressed: false
                            text: cloth.modelData.t
                            size: cloth.modelData.size
                            y: cloth.tall / 2 + 5
                            foot: 0.3
                            color: root.inkOnCloth
                        }

                        // The peg.
                        Rectangle {
                            x: -4.5
                            y: -9
                            width: 9
                            height: 22
                            radius: 2.5
                            color: "#c98b4a"
                            Rectangle {
                                y: 9
                                width: 9
                                height: 2.4
                                color: "#8d5a2a"
                            }
                        }
                    }
                }
            }
        }
    }
}
