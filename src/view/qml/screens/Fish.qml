import QtQuick
import lw.view

import "screens.js" as Screens

// A fish swimming in deep water, lit by whichever lamp it is near. The words are carried
// in on the water from where it swims away from, each as it is sung where that is known,
// sway while they stand, give way to it when it comes by, and are carried off again.
Item {
    id: root

    required property var s

    // Most of the way in by the time it is sung.
    readonly property real lead: 0.4

    readonly property var made: root.s.options

    readonly property real clock: songTime.now

    SongClock {
        id: songTime
        s: root.s
    }

    Component.onCompleted: root.turnedTo()

    Connections {
        target: root.s
        function onKChanged() { root.turnedTo(); }
    }

    // A line on its way out comes back for as long as the song is paused.
    property real going: root.s.playing ? 1 : 0
    Behavior on going { NumberAnimation { duration: 260; easing.type: Easing.InOutQuad } }

    // --- the light ------------------------------------------------------------------------

    // Four lamps that wander a little and breathe, from the two colours: where each is, from
    // the middle, how far it reaches and how strong it is.
    readonly property var spread: [[-0.68, 0.40, 0.98, 0.50], [0.64, -0.28, 0.92, 0.54],
                                   [0.02, -1.08, 0.85, 0.34], [0.90, 0.88, 0.72, 0.28]]
    readonly property var lights: [root.made.light, root.made.second, root.deeper(root.made.light),
                                   Screens.between(root.made.light, root.made.second, 0.35)]
    readonly property var glow: root.lights.map(colour => root.lightOf(colour))
    readonly property vector3d dark: Qt.vector3d(root.glow[0].x * 0.004 + 0.0004, root.glow[0].y * 0.004 + 0.0003,
                                                 root.glow[0].z * 0.004 + 0.0008)
    readonly property real half: root.height / 2
    readonly property var lamps: root.spread.map(function (lamp, i) {
        const t = root.clock;
        return Qt.vector4d(root.width / 2 * (1 + lamp[0] + 0.16 * Math.sin(t * 0.071 * (1 + i * 0.23) + i * 1.9)),
                           root.half * (1 - lamp[1] - 0.15 * Math.sin(t * 0.093 + i * 2.7)),
                           root.half * lamp[2] * (1 + 0.10 * Math.sin(t * 0.11 + i)),
                           lamp[3] * (1 + 0.28 * Math.sin(t * 0.13 + i * 2.1)));
    })

    // As light adds up: the shaders reckon in that.
    function lightOf(colour) {
        const c = Qt.color(colour);
        return Qt.vector3d(Math.pow(c.r, 2.2), Math.pow(c.g, 2.2), Math.pow(c.b, 2.2));
    }
    function deeper(colour) {
        const c = Qt.color(colour);
        return Qt.hsla((Math.max(0, c.hslHue) + 0.97) % 1, c.hslSaturation * 0.95, c.hslLightness * 0.82, 1);
    }
    // What a word there is lit by, at its brightest.
    function litBy(x, y) {
        let r = root.dark.x, g = root.dark.y, b = root.dark.z;
        for (let i = 0; i < 4; ++i) {
            const lamp = root.lamps[i], light = root.glow[i];
            const d = ((x - lamp.x) * (x - lamp.x) + (y - lamp.y) * (y - lamp.y)) / (lamp.z * lamp.z);
            const much = lamp.w * (0.75 * Math.exp(-d * 1.6) + 0.25 / (1 + 5 * d));
            r += light.x * much;
            g += light.y * much;
            b += light.z * much;
        }
        const most = Math.max(r, g, b, 0.02);
        return [r, g, b].map(v => Math.pow(v / most, 1 / 2.2));
    }

    ShaderEffect {
        anchors.fill: parent
        blending: false

        function inHalves(lamp) { return Qt.vector4d(lamp.x / root.half, lamp.y / root.half, lamp.z / root.half, lamp.w); }

        property vector2d pixels: Qt.vector2d(root.width * root.s.pixel, root.height * root.s.pixel)
        property vector2d room: Qt.vector2d(root.width / root.half, 2)
        property vector4d lampOne: inHalves(root.lamps[0])
        property vector4d lampTwo: inHalves(root.lamps[1])
        property vector4d lampThree: inHalves(root.lamps[2])
        property vector4d lampFour: inHalves(root.lamps[3])
        property vector3d lightOne: root.glow[0]
        property vector3d lightTwo: root.glow[1]
        property vector3d lightThree: root.glow[2]
        property vector3d lightFour: root.glow[3]
        property vector3d dark: root.dark

        fragmentShader: "qrc:/lw/view/screen_lamps.frag.qsb"
    }

    // --- the fish ----------------------------------------------------------------------------

    readonly property bool tall: root.width < root.height

    SwimmingFish {
        id: fish

        objectName: "fish"
        anchors.fill: parent

        look: root.made.look
        time: root.clock
        pixel: 1 / Math.max(0.01, root.s.pixel)
        bright: 1.2

        body: root.made.body
        fins: root.made.fins
        tips: root.made.tips

        lamps: root.lamps
        lights: root.lights
        dark: Qt.rgba(Math.pow(root.dark.x, 1 / 2.2), Math.pow(root.dark.y, 1 / 2.2), Math.pow(root.dark.z, 1 / 2.2), 1)

        upright: root.tall
        middle: Qt.point(root.width / 2, root.half * (root.tall ? 0.74 : 0.80))
        roam: root.tall ? Qt.size(root.width * 0.20, root.half * 0.50) : Qt.size(root.width * 0.33, root.half * 0.33)
        length: root.tall ? root.width * 0.23 : root.half * 0.62 * Math.min(1, root.width / root.height / 1.5)
        pace: 0.27
    }

    // Where it was a moment ago and before that, and how fast: the water is slow to forget it.
    readonly property var past: [0, 0.3, 0.65, 1.05, 1.5].map(function (ago) {
        const at = fish.placeAt(root.clock - ago - 0.35), before = fish.placeAt(root.clock - ago - 0.45);
        return { x: at.x, y: at.y, vx: (at.x - before.x) * 10, ago: ago };
    })

    // Which side a line comes from: the one the fish is swimming away from.
    property int side: -1
    function turnedTo() {
        root.side = fish.placeAt(root.clock).x >= fish.placeAt(root.clock - 0.1).x ? -1 : 1;
    }

    // --- the words -----------------------------------------------------------------------------

    readonly property string face: "Shrikhand"
    readonly property real size: Math.min(root.height * 0.150, root.width * 0.086)

    FontMetrics {
        id: rule
        font.family: root.face
        font.pixelSize: 200
        // Its letters are wide and lean on one another: a little more between words.
        font.wordSpacing: 12
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            objectName: "fishTurn"

            s: root.s
            rests: true

            readonly property var block: turn.text === "" || rule.font.pixelSize !== 200 || root.width < 200
                ? ({ size: root.size, lead: root.size, rows: [], w: 0, h: 0 })
                : Screens.blockOf(rule, turn.words.list, { size: root.size, width: root.width * 0.84, high: root.height * 0.46,
                                                      most: 3, lead: 1.12 })
            readonly property var written: turn.block.rows.length === 0 ? [] : Screens.placesOf(rule, turn.block.pieces, turn.block)
            readonly property int many: turn.written.length

            readonly property real lasts: turn.it.end - turn.it.t
            readonly property real entry: turn.timed ? 0.8 : Math.min(1.25, turn.lasts * 0.34)
            readonly property real exit: turn.timed ? 0.45 : Math.min(0.85, turn.lasts * 0.24)
            readonly property real gap: Math.min(0.10, 0.9 / Math.max(1, turn.many))
            readonly property real middle: root.height * (0.80 - 0.055 * turn.block.rows.length)

            visible: turn.text !== "" && (turn.coming || turn.n === root.s.k)
            opacity: turn.coming ? 0.0015 : 1

            Repeater {
                model: turn.many

                delegate: Item {
                    id: word

                    required property int index
                    readonly property var at: turn.written[word.index] || ({ x: 0, y: 0, w: 1, row: 0, text: "" })

                    readonly property real size: turn.block.size
                    readonly property real lotOne: Screens.hash(turn.n * 11 + word.index * 3) - 0.5
                    readonly property real lotTwo: Screens.hash(turn.n * 5 + word.index * 7 + 2) - 0.5

                    // How far in it is, and how far on its way off.
                    readonly property real come: root.s.posed || turn.coming ? 1
                        : Screens.clamp((turn.timed ? turn.since(word.at.s, word.index) : turn.age - word.index * turn.gap) / turn.entry)
                    readonly property real go: root.s.posed || turn.coming ? 0
                        : root.going * Screens.clamp((root.s.t + root.s.lead - turn.it.end + turn.exit + 0.02
                                                      + (turn.many - 1 - word.index) * turn.gap * 0.35) / turn.exit)
                    readonly property real here: Screens.out(word.come, 3)
                    readonly property real off: word.go * word.go

                    // Its place in the line, from the middle of the display.
                    readonly property real across: word.at.x + word.at.w / 2
                    readonly property real down: word.at.y - word.size * 0.3
                    readonly property real standX: root.width / 2 + word.across
                    readonly property real standY: turn.middle + word.down

                    // How the water the fish has stirred moves it.
                    readonly property var moved: {
                        let dx = 0, dy = 0, turned = 0;
                        if (turn.coming) {
                            return { x: 0, y: 0, turned: 0 };
                        }
                        for (let i = 0; i < root.past.length; ++i) {
                            const fish = root.past[i], vx = word.standX - fish.x, vy = turn.middle - fish.y;
                            const far = Math.sqrt(vx * vx + vy * vy) + 1, near = far / (root.height * 0.44);
                            const much = Math.exp(-near * near) * Math.exp(-fish.ago * 0.9), sway = Math.sin(1.1 + fish.ago * 3.4);
                            dx += fish.vx / root.height * 0.42 * sway * much * word.size;
                            dy += (vy / far * 0.10 + 0.05 * sway) * much * word.size;
                            turned += much * sway * 0.028 * (fish.vx < 0 ? -1 : 1);
                        }
                        const t = root.clock, along = word.across / word.size;
                        return { x: dx + Math.sin(t * 0.9 + along * 0.55) * word.size * 0.030,
                                 y: dy + Math.sin(t * 1.15 + along * 0.7 + word.at.row) * word.size * 0.050,
                                 turned: turned + 0.022 * Math.sin(t * 0.8 + word.index * 1.7) };
                    }

                    x: word.standX + word.moved.x
                       + root.side * ((1 - word.here) * word.size * (1.5 + word.lotOne)
                                      - word.off * word.size * (0.9 + word.lotTwo * 0.6))
                    y: word.standY + word.moved.y
                       + (1 - word.here) * word.size * (0.75 + word.lotTwo) * (word.index % 2 ? 1 : -0.7)
                       - word.off * word.size * (0.55 + word.lotOne * 0.5)
                    rotation: (word.moved.turned + root.side * (1 - word.here) * (0.22 + word.lotOne * 0.3)
                               + word.off * word.lotTwo * 0.3) * 180 / Math.PI
                    scale: 0.90 + 0.10 * word.here + 0.05 * word.off
                    opacity: Screens.smooth(0, 0.7, word.come) * (1 - Screens.smooth(0.1, 1, word.go))
                    visible: word.opacity > 0

                    // Written once, and then moved about as a picture.
                    Item {
                        id: sheet

                        readonly property real pad: word.size * 0.42
                        readonly property real k: word.size / 200

                        x: -width / 2
                        y: -height / 2
                        width: word.at.w + 2 * sheet.pad
                        height: word.size * 1.34 + 2 * sheet.pad

                        layer.enabled: true
                        layer.smooth: true
                        layer.mipmap: true
                        layer.textureSize: Qt.size(Math.max(1, Math.ceil(sheet.width * root.s.pixel)),
                                                   Math.max(1, Math.ceil(sheet.height * root.s.pixel)))
                        layer.effect: ShaderEffect {
                            readonly property var lit: turn.coming ? [1, 1, 1] : root.litBy(word.x, word.y)
                            readonly property color own: root.made.lyrics

                            property real water: 0.012 + 0.05 * (1 - word.here) + 0.05 * word.off
                            property real soft: 0.0055 * (Math.pow(2, Math.max(3.4 * (1 - word.here), 3.6 * word.off)) - 1)
                            property real time: turn.coming ? 0 : root.clock % 1000
                            property real shade: 0.42
                            property vector2d em: Qt.vector2d(word.size / sheet.width, word.size / sheet.height)
                            property real pixels: word.size * root.s.pixel
                            property vector3d ink: Qt.vector3d(own.r * Screens.mix(1, lit[0], 0.34),
                                                               own.g * Screens.mix(1, lit[1], 0.34),
                                                               own.b * Screens.mix(1, lit[2], 0.34))

                            fragmentShader: "qrc:/lw/view/screen_swim.frag.qsb"
                        }

                        Text {
                            x: sheet.pad
                            y: sheet.height / 2 + word.size * 0.3 - baselineOffset * sheet.k
                            text: word.at.text
                            color: "#ffffff"
                            font: rule.font
                            renderType: Text.CurveRendering
                            transform: Scale { xScale: sheet.k; yScale: sheet.k }
                        }
                    }
                }
            }
        }
    }
}
