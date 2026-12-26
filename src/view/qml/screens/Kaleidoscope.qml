import QtQuick

import "screens.js" as Screens

// Down the tube of a kaleidoscope: three mirrors, and one of four things turning
// between them. A line slides in across the middle, from the left or from the right as
// chance has it, stands there and melts away just before the next one comes, and with each
// the tube is given a turn. Where it is known when each word is sung they come one by one,
// and always from the side the next one is on, so that none has to pass another.
Item {
    id: root

    required property var s

    // Most of the way in by the time it is sung.
    readonly property real lead: 0.35

    readonly property var made: root.s.options
    readonly property string look: root.made.look
    readonly property var files: ({ petals: "petals", glass: "beads", cover: "facets", marbling: "marbling" })

    // Which side each line comes from and how far the tube has been turned by then: as
    // if drawn from a hat, but the same for the same song and never three times running
    // from one side.
    readonly property var ways: {
        const from = [], turned = [0];
        let seed = 0;
        for (let c = 0; c < root.s.title.length; ++c) {
            seed += root.s.title.charCodeAt(c);
        }
        for (let i = 0; i <= root.s.turns.length; ++i) {
            let side = Screens.hash(i + seed) > 0.5 ? 1 : -1;
            if (i > 1 && from[i - 1] === side && from[i - 2] === side) {
                side = -side;
            }
            from.push(side);
            turned.push(turned[i] - side * (0.2 + 0.12 * Screens.hash(i + seed + 0.5)));
        }
        return { from: from, turned: turned };
    }
    readonly property real turned: {
        const k = Math.max(0, Math.min(root.s.k, root.ways.from.length - 1));
        const long_ = Math.min(3.4, root.s.now.end - root.s.now.t);
        return Screens.mix(root.ways.turned[k], root.ways.turned[k + 1], Screens.out(root.s.age / long_, 3));
    }

    // A line on its way out comes back for as long as the song is paused.
    property real going: root.s.playing ? 1 : 0
    Behavior on going { NumberAnimation { duration: 260; easing.type: Easing.InOutQuad } }

    // --- what the mirrors look at -------------------------------------------------------

    // As light is added up: the shaders reckon in that.
    function light(colour) {
        const c = Qt.color(colour);
        return Qt.vector3d(Math.pow(c.r, 2.2), Math.pow(c.g, 2.2), Math.pow(c.b, 2.2));
    }

    // How long a mirror is, and in how many pixels what stands between them is drawn: a
    // few more than are seen, and no more than a small graphics chip can do with every
    // frame.
    readonly property real side: root.height * 0.52
    readonly property int fine: Math.round(Screens.clamp(root.side * root.s.pixel * 1.2, 256, 1024))

    ShaderEffect {
        id: tile

        width: 1120
        height: 986
        visible: false
        blending: false

        readonly property real zoom: root.look === "petals" ? 1.95 : root.look === "glass" ? 2.3 : root.look === "marbling" ? 1.9 : 1

        property real time: root.s.t
        property real turn: root.turned + root.s.t * 0.05
        property real grain: tile.zoom * 1.2 / root.fine
        property vector3d ground: root.light(root.look === "petals" ? root.made.throat : root.made.background)
        property vector3d one: root.light(root.look === "petals" ? root.made.fold : root.made.first)
        property vector3d two: root.light(root.look === "petals" ? root.made.petals : root.made.second)
        property vector3d three: root.light(root.look === "petals" ? root.made.rim
                                            : root.look === "cover" ? root.s.tones.pale : root.made.third)
        property vector3d four: root.light(root.look === "petals" ? root.made.pollen : root.made.fourth)
        property vector3d five: root.light(root.look === "petals" ? root.made.behind : root.made.fifth)
        property var cover: art

        fragmentShader: "qrc:/lw/view/screen_" + (root.files[root.look] || "petals") + ".frag.qsb"
    }

    ShaderEffectSource {
        id: piece

        sourceItem: tile
        visible: false
        smooth: true
        mipmap: true
        textureSize: Qt.size(root.fine, root.fine)
    }

    // The cover, for the one that is made of it. A wide one is cut to its middle.
    Sleeve {
        id: sleeve

        width: 640
        height: 640
        visible: false
        source: root.look === "cover" ? root.s.art : ""
        picture: Component {
            Item {
                id: whole

                property url source
                readonly property int status: image.status

                CoverPlain {
                    anchors.fill: parent
                    visible: image.status !== Image.Ready
                    tones: root.s.tones
                }

                Image {
                    id: image

                    anchors.fill: parent
                    source: whole.source
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    cache: false
                    mipmap: true
                }
            }
        }
    }

    ShaderEffectSource {
        id: art

        sourceItem: sleeve
        visible: false
        smooth: true
        textureSize: Qt.size(1024, 1024)
    }

    // --- the mirrors ----------------------------------------------------------------------

    // The words are in the middle, and need as much room as they are high.
    readonly property var front: root.s.k % 2 === 0 ? slots.itemAt(0) : slots.itemAt(1)
    readonly property real tall: root.front !== null ? root.front.block.h : 0
    property real room: root.tall
    Behavior on room { NumberAnimation { duration: 600; easing.type: Easing.InOutQuad } }

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var pattern: piece
        property real wide: root.width / root.height
        property real side: root.side / root.height
        property real frame: 0.21 + 0.05 * Math.sin(root.s.t * 0.07)
        property real soft: Math.max(0, Math.log2(root.fine * 0.95 / Math.max(1, root.side * root.s.pixel)))
        property real reach: Math.max(0.125, 0.62 * root.room / root.height)
        property real stir: root.s.t % 1
        property vector2d pixels: Qt.vector2d(root.width * root.s.pixel, root.height * root.s.pixel)

        fragmentShader: "qrc:/lw/view/screen_mirrors.frag.qsb"
    }

    // --- the words --------------------------------------------------------------------------

    readonly property string face: "Playfair Display"
    readonly property int weight: 800
    readonly property real size: Math.min(root.height * 0.118, root.width * 0.078)

    FontMetrics {
        id: rule
        font.family: root.face
        font.weight: root.weight
        font.pixelSize: 200
    }

    Repeater {
        id: slots

        model: 2

        delegate: Said {
            id: turn

            objectName: "kaleidoscopeTurn"

            s: root.s
            rests: true

            readonly property var block: turn.text === "" || rule.font.pixelSize !== 200 || root.width < 200
                ? ({ size: root.size, lead: root.size, rows: [], w: 0, h: 0 })
                : Screens.blockOf(rule, turn.words.list, { size: root.size, width: root.width * 0.86, high: root.height * 0.5,
                                                      most: 2, lead: 1.14 })
            readonly property var written: turn.block.rows.length === 0 ? [] : turn.trained(Screens.placesOf(rule, turn.block.pieces, turn.block))
            readonly property int from: turn.timed ? (turn.fromRight ? -1 : 1) : root.ways.from[Math.max(0, Math.min(turn.n, root.ways.from.length - 1))]

            readonly property real lasts: turn.it.end - turn.it.t
            readonly property real entry: turn.timed ? 0.95 : Math.min(1.55, turn.lasts * 0.46)
            // How long it has been there, and how far it is on its way out.
            readonly property real been: root.s.posed ? 9 : turn.age
            readonly property real melted: root.s.posed ? 0
                : root.going * Screens.smooth(turn.timed ? 0.4 : Math.min(1.25, turn.lasts * 0.3), 0, turn.it.end - root.s.t - root.s.lead)
            // It never stands quite still: on the way it came, a little further.
            // One that only waits stands still, or it would be drawn anew all the time.
            readonly property real now: turn.coming ? 0 : root.s.t
            readonly property real drift: turn.from * turn.block.size * 0.3
                * (0.5 - Screens.clamp((root.s.t + root.s.lead - turn.it.t) / Math.min(turn.lasts, 60)))

            visible: turn.text !== "" && (turn.coming || (turn.n === root.s.k && turn.melted < 1 && turn.been > 0))
            opacity: turn.coming ? 0.0015 : 1

            // The words in the order they come in: the one that has furthest to go first,
            // and the second row from the other side.
            function trained(list) {
                const rows = {};
                list.forEach(word => (rows[word.row] = rows[word.row] || []).push(word));
                Object.keys(rows).forEach(function (row) {
                    const side = turn.timed ? turn.from : turn.from * (row % 2 ? -1 : 1), many = rows[row].length;
                    rows[row].sort((a, b) => side * (a.x - b.x));
                    rows[row].forEach(function (word, i) {
                        word.side = side;
                        word.after = i * Math.min(0.085, 0.5 * turn.entry / many) + 0.12 * Math.min(2, row);
                    });
                });
                return list;
            }

            // Only as high as the words need, since it is drawn anew with every frame.
            Item {
                id: strip

                readonly property real pad: turn.block.size * 0.75
                readonly property real up: (root.height - strip.height) / 2

                y: Math.round(strip.up * root.s.pixel) / root.s.pixel
                width: root.width
                height: turn.block.h + 2 * strip.pad
                scale: 1 + 0.035 * turn.melted

                layer.enabled: true
                layer.smooth: true
                layer.mipmap: true
                layer.textureSize: Qt.size(Math.max(1, Math.ceil(strip.width * root.s.pixel)),
                                           Math.max(1, Math.ceil(strip.height * root.s.pixel)))
                layer.effect: ShaderEffect {
                    property real gone: turn.melted
                    property vector2d em: Qt.vector2d(turn.block.size / strip.width, turn.block.size / strip.height)
                    property real pixels: turn.block.size * root.s.pixel

                    fragmentShader: "qrc:/lw/view/screen_adrift.frag.qsb"
                }

                Repeater {
                    model: turn.written.length

                    delegate: Item {
                        id: word

                        required property int index
                        readonly property var at: turn.written[word.index] || null
                        readonly property real been: word.at === null ? 0 : turn.timed ? turn.since(word.at.s, word.index) : turn.been - word.at.after
                        readonly property real away: 1 - Screens.out(word.been / turn.entry, 4.2)
                        readonly property real side: word.at !== null ? word.at.side : 1
                        readonly property real k: turn.block.size / 200

                        x: root.width / 2 + turn.drift + (word.at !== null ? word.at.x + word.at.w / 2 : 0)
                           + word.side * word.away * (root.width / 2 + turn.block.w / 2 + turn.block.size)
                        y: strip.height / 2 + (word.at !== null ? word.at.y : 0) - turn.block.size * 0.3
                           + Math.sin(turn.now * 1.1 + word.index * 1.9) * turn.block.size * 0.018
                        rotation: word.side * 5 * word.away + 0.35 * Math.sin(turn.now * 0.8 + word.index * 2.3)

                        Text {
                            x: word.at !== null ? -word.at.w / 2 : 0
                            y: turn.block.size * 0.3 - baselineOffset * word.k
                            text: word.at !== null ? word.at.text : ""
                            color: root.made.lyrics
                            font: rule.font
                            renderType: Text.CurveRendering
                            transform: Scale { xScale: word.k; yScale: xScale }
                        }
                    }
                }
            }
        }
    }
}
