import QtQuick
import "singing.js" as Singing

// The whole song painted on one wall seen at an angle, every row as wide as
// the wall, and the view moving down it line by line. What is still to be
// sung is there faintly; each word is painted in as it comes, in the accent
// while its line is sung.
Sung {
    id: root

    frameWidth: 720
    frameHeight: 400
    ownFamily: "Oswald"
    weight: Font.Bold

    readonly property real wallWidth: 640

    // The most of the wall there is room for from the top of the stage to its
    // foot, where it comes nearest.
    readonly property real wallHeight: (root.down - 56) / 1.2
    readonly property var wall: root.painted(root.lines, root.family)

    // Every line's rows, each set to the wall's width: broken into as many as
    // come closest to a middling size, and one under another down the wall.
    function painted(lines) {
        const place = [];
        let y = 0;
        const space = 0.24;
        for (const line of lines) {
            const words = line.words.map(word => Object.assign({}, word, { t: root.host.capitals(word.t) }));
            let best = null;
            for (let rows = 1; rows <= Math.min(3, words.length); ++rows) {
                const set = root.set(words, { size: 1, width: 1000, rows: 1, gap: space });
                const broken = Singing.evenly(set.words.map(word => word.w), space, rows, set.width + 1).map(row => {
                    const across = row.reduce((sum, i) => sum + set.words[i].w, 0) + space * (row.length - 1);
                    return { row: row, across: across, size: Math.min(150, root.wallWidth / across) };
                });
                if (best !== null && broken.reduce((sum, row) => sum + row.size * 0.98, 0) > root.wallHeight) {
                    break;
                }
                const off = broken.reduce((sum, row) => sum + Math.abs(Math.log(row.size / 92)), 0) / broken.length;
                if (best === null || off < best.off) {
                    best = { off: off, rows: broken, wide: set.words.map(word => word.w) };
                }
            }
            const out = [];
            const from = y;
            for (const row of best.rows) {
                const at = Singing.stood(row.row, words.map(word => word.t), best.wide, space).at;
                for (const i of row.row) {
                    out.push(Object.assign({}, words[i], { x: at[i] * row.size, y: y + row.size * 0.49, size: row.size }));
                }
                y += row.size * 0.98;
            }
            place.push({ words: out, y: (from + y) / 2, tall: y - from });
            y += 6;
        }
        return place;
    }

    // Where on the wall the view is, going on to a line as it starts.
    readonly property real looking: {
        if (root.wall.length === 0) {
            return 0;
        }
        if (root.line === null || root.current >= root.wall.length) {
            return root.wall[0].y;
        }
        const from = root.current > 0 ? root.wall[root.current - 1].y : root.wall[0].y - 60;
        return Singing.lerp(from, root.wall[root.current].y,
                            Singing.out5((root.now - root.line.s) / root.pace / 0.75));
    }

    // The wall's turn, swaying a little, and as much of it seen as fits.
    readonly property real turn: 0.46 + 0.1 * Math.sin(root.now * 0.33)

    Item {
        id: seen

        x: root.across / 2
        y: root.down / 2
        rotation: -2.4

        Item {
            transform: Matrix4x4 {
                readonly property real c: Math.cos(root.turn)
                readonly property real s: Math.sin(root.turn)

                // Turned about the upright line through its middle and seen
                // from nine hundred units away.
                matrix: Qt.matrix4x4(c, 0, 0, 0,
                                     0, 1, 0, 0,
                                     0, 0, 1, 0,
                                     s / 900, 0, 0, 1)
            }

            Repeater {
                model: 9

                delegate: SungLine {
                    id: row

                    sung: root
                    places: 9
                    behind: 4
                    before: 100000
                    after: 100000

                    readonly property var painting: at >= 0 && at < root.wall.length ? root.wall[at] : null
                    readonly property real going: Singing.out3(gone() / 0.5)

                    // How many lines ago it was sung, for one that has been.
                    readonly property real age: root.line === null ? 0
                                                : root.current - at - 1
                                                  + Singing.out3((root.now - root.line.s) / root.pace / 0.5)

                    Repeater {
                        model: row.painting ? row.painting.words : []

                        delegate: SungWord {
                            required property var modelData

                            readonly property real since: row.since(modelData)
                            readonly property real from: modelData.y - root.looking

                            // Gone towards the top and the foot of the stage.
                            readonly property real edge: Singing.clamp((root.down / 2 - Math.abs(from)
                                                                        - modelData.size * 0.62) / 40)

                            sung: root
                            text: modelData.t
                            size: modelData.size
                            foot: 0.4
                            x: modelData.x
                            y: from
                            color: since > 0 ? Singing.mixed(root.accent, root.ink, row.going) : root.ink
                            opacity: edge * (since > 0
                                             ? Singing.lerp(0.12, row.sungNow ? 1 : Singing.clamp(0.8 - 0.2 * Math.max(0, row.age - 1), 0.2),
                                                            Singing.clamp(since / 0.12))
                                             : 0.12)
                            scale: since > 0 ? 1 + 0.3 * (1 - Singing.spring(since, 3, 0.75)) : 1
                        }
                    }
                }
            }
        }
    }
}
