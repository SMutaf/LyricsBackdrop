import QtQuick
import lw.view

import "screens.js" as Screens
import "smoke.js" as Smoke

// A cloud of smoke in one colour over another. It bursts out of the corner with a new
// song, is held back at once and flows on slowly behind the words for as long as the song
// lasts, and is drawn in again as the song ends. The words are thrown out of it, each as it
// is sung where that is known, carried along, and pushed on out of the picture.
Item {
    id: root

    required property var s

    readonly property real lead: 0.3

    readonly property var made: root.s.options

    // As light adds up: the shaders reckon in that.
    function lightOf(colour) {
        const c = Qt.color(colour);
        return Qt.vector3d(Math.pow(c.r, 2.2), Math.pow(c.g, 2.2), Math.pow(c.b, 2.2));
    }
    function asIs(colour) {
        const c = Qt.color(colour);
        return Qt.vector3d(c.r, c.g, c.b);
    }

    // --- how it stands ----------------------------------------------------------------------

    // How long the smoke of this song has been coming out, and what follows from it, moved
    // to rather than jumped to where the song is moved about in.
    property real since: 0
    property real front: 0
    property real rate: 0
    property real flow: 0
    property real home: 0
    property real calm: 0

    // The smoke of the song before, where that one was left in the middle, and for how long
    // it has been drawn in.
    property var stood: null
    property real drawn: 0

    readonly property string playing: root.s.title + "\n" + root.s.artist
    onPlayingChanged: {
        root.stood = root.front > 0.05 ? { front: root.front, home: root.home, calm: root.calm } : null;
        root.drawn = 0;
        root.since = 0;
    }

    function untilOver() {
        const lasts = root.s.lyrics.trackDurationMs / 1000;
        return lasts > 0 ? lasts - root.s.t : 1e6;
    }

    function blow(seconds) {
        const was = root.front;
        if (root.stood !== null) {
            root.drawn += seconds;
            const now = Smoke.drawnIn(root.stood, root.drawn);
            root.front = now.front;
            root.home = now.home;
            root.calm = now.calm;
            root.stood = root.drawn >= Smoke.late ? null : root.stood;
        } else if (root.s.title !== "") {
            root.since += seconds;
            const now = Smoke.at(root.since, root.untilOver()), soft = 1 - Math.exp(-seconds * 2.4);
            root.front += Screens.clamp(now.front - root.front, -3.4 * seconds, 1.25 * seconds);
            root.flow += now.flow * seconds;
            root.home += (now.home - root.home) * soft;
            root.calm += (now.calm - root.calm) * soft;
        }
        root.rate = (root.front - was) / Math.max(0.001, seconds);
    }

    SongClock {
        id: songTime
        s: root.s
        onStepped: seconds => { if (!leaving.running) { root.blow(seconds); } }
    }

    // What a song left behind goes even where no other one is playing yet.
    FrameAnimation {
        id: leaving
        running: root.stood !== null && root.s.running && !root.s.playing
        onTriggered: root.blow(Math.min(0.1, leaving.frameTime))
    }

    // In a picture, and where it is opened while the song is paused, it is there already.
    readonly property bool posed: root.s.posed
    onPosedChanged: root.settle(root.posed)
    Component.onCompleted: root.settle(root.posed || !root.s.playing)
    function settle(there) {
        if (!there || root.s.title === "") { return; }
        const now = Smoke.at(30, root.posed ? 1e6 : Math.max(6, root.untilOver()));
        root.since = 30;
        root.front = now.front;
        root.flow = 0.5;
        root.home = now.home;
        root.calm = now.calm;
    }

    // --- the smoke ----------------------------------------------------------------------------

    // What it is made of, written once.
    component Billow: ShaderEffectSource {
        id: kept

        property real small: 0

        live: false
        visible: false
        smooth: true
        textureSize: Qt.size(1560, 1430)
        sourceItem: ShaderEffect {
            width: 1560
            height: 1430
            visible: false
            blending: false

            property real small: kept.small

            fragmentShader: "qrc:/lw/view/screen_billow.frag.qsb"
        }
    }

    Billow { id: largeOnes }
    Billow { id: smallOnes; small: 1 }

    // In how many dots it is worked out. That takes the graphics card long, and smoke is
    // soft: drawn out from these it looks the same as from all that the display has.
    readonly property size few: Qt.size(Math.round(root.width / root.height * 270 / 2) * 2, 270)

    ShaderEffect {
        id: jet

        width: root.few.width
        height: root.few.height
        visible: false
        blending: false

        property var large: largeOnes
        property var small: smallOnes
        property real front: root.front
        property real home: root.front + root.home
        property real flow: root.flow
        property real puff: root.calm * (0.030 * Math.sin(root.flow * 17) + 0.022 * Math.sin(root.flow * 29 + 1.3)
                                         + 0.012 * Math.sin(root.flow * 53 + 0.4))
        property real sway: 0.034 * root.calm
        property real zoom: 1 + 0.03 * Screens.smooth(Smoke.burst - 0.1, Smoke.most, root.front)
        property real wide: root.width / root.height
        property vector2d pixels: Qt.vector2d(root.few.width, root.few.height)

        fragmentShader: "qrc:/lw/view/screen_smoke.frag.qsb"
    }

    ShaderEffectSource {
        id: workedOut

        sourceItem: jet
        visible: false
        smooth: true
        textureSize: root.few
    }

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var worked: workedOut
        property vector2d pixels: Qt.vector2d(root.width * root.s.pixel, root.height * root.s.pixel)
        property vector2d few: Qt.vector2d(root.few.width, root.few.height)
        property vector3d ground: root.lightOf(root.made.background)
        property vector3d smoke: root.lightOf(root.made.smoke)

        fragmentShader: "qrc:/lw/view/screen_smoke_paint.frag.qsb"
    }

    BlownDust {
        anchors.fill: parent
        opacity: root.rate < -0.5 ? Screens.smooth(0, 1.6, root.front) : 1
        time: root.front + Math.max(0, root.flow) * 3.2
        rate: Math.abs(root.rate) + Smoke.slow * 3.2
        zoom: jet.zoom
        color: root.made.smoke
        pixel: 1 / Math.max(0.01, root.s.pixel)
    }

    // --- the words ------------------------------------------------------------------------------

    readonly property string face: "Archivo Black"
    readonly property real size: Math.min(root.height * 0.165, root.width * 0.088)

    // A line on its way out comes back for as long as the song is paused.
    property real going: root.s.playing ? 1 : 0
    Behavior on going { NumberAnimation { duration: 260; easing.type: Easing.InOutQuad } }

    // Light words have a shadow of their own, where they are not another colour in the smoke.
    readonly property real shade: Screens.brightness(Qt.color(root.made.lyrics)) > 0.4
                                  && Qt.colorEqual(root.made.over, root.made.lyrics) ? 0.5 : 0

    FontMetrics {
        id: rule
        font.family: root.face
        font.pixelSize: 200
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            objectName: "smokeTurn"

            s: root.s
            rests: true

            readonly property var block: turn.text === "" || rule.font.pixelSize !== 200 || root.width < 200
                ? ({ size: root.size, lead: root.size, rows: [], w: 0, h: 0 })
                : Screens.blockOf(rule, turn.words.list, { size: root.size, width: root.width * 0.80, high: root.height * 0.56,
                                                      most: 3, lead: 1.04 })
            readonly property var written: turn.block.rows.length === 0 ? [] : Screens.placesOf(rule, turn.block.pieces, turn.block)
            readonly property real lasts: Math.min(60, turn.it.end - turn.it.t)
            readonly property var room: ({ wide: root.width, high: root.height, mx: root.width * 0.53, my: root.height * 0.43,
                                           size: turn.block.size, lasts: turn.lasts, flow: turn.coming ? 0 : root.flow })
            // How long it still is there; paused, it is not going anywhere.
            readonly property real remains: turn.coming || root.s.posed ? 9
                : Screens.mix(9, turn.it.end - root.s.t - root.s.lead, root.going)
            readonly property real been: turn.coming || root.s.posed ? 9 : turn.age

            visible: turn.text !== "" && (turn.coming || turn.n === root.s.k)
            // The name of a song comes and goes with its smoke. The time does not, nor the
            // name of one that is not playing.
            opacity: turn.coming ? 0.0015 : !turn.it.rest || root.s.posed || root.s.title === "" ? 1
                : Screens.mix(1, Screens.smooth(0.3, 1.8, root.front), root.going)

            Repeater {
                model: turn.written.length

                delegate: Item {
                    id: word

                    required property int index
                    readonly property var at: turn.written[word.index] || ({ x: 0, y: 0, w: 1, row: 0, text: "" })
                    readonly property var part: ({ cx: word.at.x + word.at.w / 2, cy: word.at.y - turn.block.size * 0.36,
                                                   nth: turn.timed ? 0 : word.index, many: turn.written.length,
                                                   one: Screens.hash(turn.n * 13 + word.index) - 0.5,
                                                   two: Screens.hash(turn.n * 7 + word.index * 3 + 5) - 0.5 })
                    readonly property real been: turn.timed && !root.s.posed ? turn.since(word.at.s, word.index) : turn.been
                    readonly property var now: Smoke.wordAt(word.part, turn.room, word.been, turn.remains)
                    // And where it was while a picture of it is taken.
                    readonly property var before: turn.coming || root.s.posed ? word.now
                        : Smoke.wordAt(word.part, turn.room, word.been - 0.022, turn.remains + 0.022)

                    x: word.now.x
                    y: word.now.y
                    scale: word.now.big
                    rotation: word.now.turned * 180 / Math.PI
                    opacity: word.now.fade
                    visible: word.now.there

                    // Written once, and then moved about as a picture.
                    Item {
                        id: sheet

                        readonly property real pad: turn.block.size * 0.62
                        readonly property real k: turn.block.size / 200

                        x: -width / 2
                        y: -height / 2
                        width: word.at.w + 2 * sheet.pad
                        height: turn.block.size * 1.3 + 2 * sheet.pad

                        layer.enabled: true
                        layer.smooth: true
                        layer.mipmap: true
                        layer.textureSize: Qt.size(Math.max(1, Math.ceil(sheet.width * root.s.pixel)),
                                                   Math.max(1, Math.ceil(sheet.height * root.s.pixel)))
                        layer.effect: ShaderEffect {
                            id: seen

                            readonly property real c: Math.cos(word.now.turned) * word.now.big
                            readonly property real n: Math.sin(word.now.turned) * word.now.big

                            // The way it has come, as it lies on the sheet.
                            readonly property real dx: word.before.x - word.now.x
                            readonly property real dy: word.before.y - word.now.y
                            readonly property bool quick: seen.dx * seen.dx + seen.dy * seen.dy
                                                          > turn.block.size * turn.block.size * 0.0004
                            readonly property real over_: 1 / Math.max(0.01, word.now.big * word.now.big)

                            property var worked: workedOut
                            property real shade: root.shade
                            property vector2d flown: !seen.quick ? Qt.vector2d(0, 0)
                                : Qt.vector2d((seen.dx * seen.c + seen.dy * seen.n) * seen.over_ / sheet.width,
                                              (seen.dy * seen.c - seen.dx * seen.n) * seen.over_ / sheet.height)
                            property vector2d em: Qt.vector2d(turn.block.size / sheet.width, turn.block.size / sheet.height)
                            property real pixels: turn.block.size * root.s.pixel
                            property real veil: Screens.smooth(0, 0.35, word.now.off)
                            property vector3d ink: root.asIs(root.made.lyrics)
                            property vector3d over: root.asIs(root.made.over)
                            property vector2d corner: Qt.vector2d(
                                (word.now.x - (sheet.width * seen.c - sheet.height * seen.n) / 2) / root.width,
                                (word.now.y - (sheet.width * seen.n + sheet.height * seen.c) / 2) / root.height)
                            property vector2d along: Qt.vector2d(sheet.width * seen.c / root.width, sheet.width * seen.n / root.height)
                            property vector2d down: Qt.vector2d(-sheet.height * seen.n / root.width, sheet.height * seen.c / root.height)

                            fragmentShader: "qrc:/lw/view/screen_blown.frag.qsb"
                        }

                        Text {
                            x: sheet.pad
                            y: sheet.height / 2 + turn.block.size * 0.36 - baselineOffset * sheet.k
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
