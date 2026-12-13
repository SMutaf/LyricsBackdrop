import QtQuick
import QtQuick.Shapes
import QtQuick.Effects

import "card_specs.js" as Specs

// The front of a 1970s stereo receiver: brushed aluminium between walnut
// cheeks.
//
// Everything on it is lit by one lamp, high and to the left, so the metal,
// the wood, the glass and the knobs all agree about where the light comes
// from: the top edges catch it, the feet fall into shade, and whatever
// stands proud of the faceplate throws its shadow down and to the right.
//
// Most of its top is the tuning dial, a window of dark glass set into the
// plate and lit warm from behind, and the words glow in it as a station
// would. Along its foot runs the frequency scale, and the red pointer
// travels along it as the song goes. At the dial's right end two VU meters
// swing to the music with a meter's own slow, damped swing. Below: the
// song's name engraved like the model's name, the singer, a power lamp,
// four small knobs and the big tuning knob, which has turned as far as the
// pointer has travelled.
Item {
    id: look

    property Item card

    // The dial's glass and its scale in the card's colour, as set.
    function dial(designed) {
        return look.card !== null ? look.card.keyed(designed, true) : designed;
    }
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("hifi", look.width, look.height)
    readonly property real w: look.width
    readonly property real h: look.height
    // One unit: the receiver is drawn on a plate 384 units high.
    readonly property real u: look.h / 384
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property var rhythm: look.card !== null ? look.card.rhythm : null
    readonly property bool hearing: look.rhythm !== null && look.rhythm.active && look.playing
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0
    readonly property rect words: Specs.wordsArea("hifi", look.w, look.h)

    // The same scratches and grain every time it is drawn.
    function seeded(seed) {
        let s = seed;
        return function () {
            s = (s * 16807) % 2147483647;
            return (s - 1) / 2147483646;
        };
    }

    // --- the walnut cheeks -------------------------------------------------

    component Cheek: Item {
        id: cheek

        property bool far: false

        width: look.p.cheek
        height: look.h

        Rectangle {
            anchors.fill: parent
            radius: 6 * look.u
            color: "#4a2c19"
        }

        // The grain, wandering down the board.
        Canvas {
            anchors.fill: parent
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                const c = getContext("2d");
                c.reset();
                const rnd = look.seeded(cheek.far ? 911 : 577);
                for (let i = 0; i < 70; ++i) {
                    const x0 = rnd() * width;
                    c.strokeStyle = rnd() < 0.5 ? "rgba(20,8,2,0.35)" : "rgba(150,95,55,0.25)";
                    c.lineWidth = (0.6 + rnd() * 1.4) * look.u;
                    c.beginPath();
                    c.moveTo(x0, 0);
                    for (let y = 0; y <= height; y += 12 * look.u) {
                        c.lineTo(x0 + Math.sin(y / ((30 + i % 7 * 6) * look.u) + i) * (1.5 + i % 3) * look.u, y);
                    }
                    c.stroke();
                }
            }
        }

        // Rounded: lit on the side towards the lamp, dark round the back.
        Rectangle {
            anchors.fill: parent
            radius: 6 * look.u
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: cheek.far ? Qt.rgba(0, 0, 0, 0.45) : Qt.rgba(1, 0.85, 0.7, 0.22) }
                GradientStop { position: 0.35; color: Qt.rgba(1, 0.9, 0.8, 0.08) }
                GradientStop { position: 1.0; color: cheek.far ? Qt.rgba(1, 0.85, 0.7, 0.1) : Qt.rgba(0, 0, 0, 0.5) }
            }
        }

        // Oiled: a soft gloss near the top.
        Rectangle {
            anchors.fill: parent
            radius: 6 * look.u
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.18) }
                GradientStop { position: 0.25; color: "transparent" }
                GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.25) }
            }
        }
    }

    Cheek { x: 0 }
    Cheek { x: look.w - look.p.cheek; far: true }

    // --- the faceplate -----------------------------------------------------

    Item {
        id: plate

        x: look.p.cheek
        width: look.w - look.p.cheek * 2
        height: look.h

        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#dfe1e4" }
                GradientStop { position: 0.55; color: "#c4c7cc" }
                GradientStop { position: 1.0; color: "#a9adb3" }
            }
        }

        // The brushing: a great many fine scratches, all one way.
        Canvas {
            anchors.fill: parent
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                const c = getContext("2d");
                c.reset();
                const rnd = look.seeded(4242);
                c.lineWidth = 0.5;
                const n = Math.round(2600 * width * height / (892 * 384));
                for (let i = 0; i < n; ++i) {
                    const y = Math.floor(rnd() * height) + 0.5;
                    const x = rnd() * width;
                    const len = (40 + rnd() * 260) * look.u;
                    c.strokeStyle = rnd() < 0.5 ? "rgba(255,255,255," + (0.05 + rnd() * 0.12) + ")"
                                                : "rgba(0,0,0," + (0.03 + rnd() * 0.07) + ")";
                    c.beginPath();
                    c.moveTo(x, y);
                    c.lineTo(x + len, y);
                    c.stroke();
                }
            }
        }

        // Brushed metal throws its light in a band across the grain.
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop { position: 0.22; color: Qt.rgba(1, 1, 1, 0.32) }
                GradientStop { position: 0.36; color: "transparent" }
                GradientStop { position: 0.72; color: Qt.rgba(1, 1, 1, 0.1) }
                GradientStop { position: 0.8; color: "transparent" }
            }
        }

        // The top edge catches the light; the foot falls into shade.
        Rectangle { width: parent.width; height: Math.max(1, 2 * look.u); color: Qt.rgba(1, 1, 1, 0.85) }
        Rectangle {
            y: parent.height - height
            width: parent.width
            height: Math.max(1, 3 * look.u)
            color: Qt.rgba(0, 0, 0, 0.35)
        }
    }

    // --- the dial ----------------------------------------------------------

    // The chrome bezel round it, bright where it faces up and down.
    Rectangle {
        x: look.p.dialX - 5 * look.u
        y: look.p.dialY - 5 * look.u
        width: look.p.dialW + 10 * look.u
        height: look.p.dialH + 10 * look.u
        radius: 7 * look.u
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#7c8188" }
            GradientStop { position: 0.06; color: "#f4f6f8" }
            GradientStop { position: 0.5; color: "#a6abb2" }
            GradientStop { position: 0.94; color: "#e6e9ec" }
            GradientStop { position: 1.0; color: "#6a6f76" }
        }
    }

    Item {
        id: dial

        x: look.p.dialX
        y: look.p.dialY
        width: look.p.dialW
        height: look.p.dialH

        Rectangle {
            anchors.fill: parent
            radius: 4 * look.u
            color: "#07121c"
        }

        // The lamp behind the glass, falling off towards the corners.
        Shape {
            anchors.fill: parent
            opacity: look.playing ? 1.0 : 0.45

            Behavior on opacity {
                NumberAnimation { duration: 600 }
            }

            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: dial.width * 0.38
                    centerY: dial.height * 0.55
                    centerRadius: dial.width * 0.42
                    focalX: centerX
                    focalY: centerY
                    GradientStop { position: 0.0; color: look.dial("#3a6f86") }
                    GradientStop { position: 0.55; color: look.dial("#123245") }
                    GradientStop { position: 1.0; color: "#07121c" }
                }

                PathRectangle { width: dial.width; height: dial.height; radius: 4 * look.u }
            }
        }

        Text {
            x: look.words.x - dial.x
            y: 14 * look.u
            text: "STEREO"
            color: look.playing ? "#ffb347" : Qt.rgba(1, 0.75, 0.3, 0.2)
            font.family: "Bahnschrift"
            font.pixelSize: Math.round(12 * look.u)
            font.letterSpacing: 2 * look.u
        }

        // The frequency scale, glowing a little.
        Item {
            id: tuner

            x: look.words.x - dial.x
            y: dial.height - 54 * look.u
            width: look.words.width
            height: 40 * look.u
            visible: false

            Repeater {
                model: 41

                Rectangle {
                    required property int index

                    x: index * tuner.width / 40
                    y: index % 5 === 0 ? 0 : 6 * look.u
                    width: Math.max(1, 1.5 * look.u)
                    height: (index % 5 === 0 ? 14 : 8) * look.u
                    color: look.dial("#bfefff")
                }
            }

            Repeater {
                model: [88, 92, 96, 100, 104, 108]

                Text {
                    required property int index
                    required property int modelData

                    x: index * 8 * tuner.width / 40 - width / 2
                    y: 18 * look.u
                    text: modelData
                    color: look.dial("#bfefff")
                    font.family: "Bahnschrift"
                    font.pixelSize: Math.round(13 * look.u)
                }
            }
        }

        MultiEffect {
            anchors.fill: tuner
            source: tuner
            opacity: look.playing ? 1.0 : 0.55
            shadowEnabled: true
            shadowColor: look.dial("#59d6ff")
            shadowBlur: 0.5
            shadowOpacity: 0.9
            shadowHorizontalOffset: 0
            shadowVerticalOffset: 0
            autoPaddingEnabled: true
        }

        // The pointer, red and lit, travelling as the song goes.
        Item {
            id: needle

            visible: false
            width: 3 * look.u
            height: 58 * look.u

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "#ff3b2a"
            }
        }

        MultiEffect {
            x: tuner.x + tuner.width * look.progress - needle.width / 2
            y: tuner.y - 14 * look.u
            width: needle.width
            height: needle.height
            source: needle
            shadowEnabled: true
            shadowColor: "#ff2a10"
            shadowBlur: 0.6
            shadowOpacity: 1
            shadowHorizontalOffset: 0
            shadowVerticalOffset: 0
            autoPaddingEnabled: true

            Behavior on x {
                NumberAnimation { duration: 900; easing.type: Easing.InOutQuad }
            }
        }

        // --- the meters ----------------------------------------------------

        component Meter: Item {
            id: meter

            // From nothing to full, before the needle's swing.
            property real level: 0
            readonly property real angle: -42 + 84 * Math.max(0, Math.min(1.04, meter.level))

            width: 112 * look.u
            height: 120 * look.u

            // Set into the glass: a dark rim round it.
            Rectangle {
                anchors.fill: parent
                anchors.margins: -3 * look.u
                radius: 4 * look.u
                color: "#02070b"
            }

            Rectangle {
                anchors.fill: parent
                radius: 2 * look.u
                gradient: Gradient {
                    GradientStop { position: 0.0; color: look.playing ? "#fff3d2" : "#d9cfb3" }
                    GradientStop { position: 1.0; color: look.playing ? "#e2c88c" : "#b8ad8f" }
                }
            }

            // Lit from behind, warmest in the middle.
            Shape {
                anchors.fill: parent

                ShapePath {
                    strokeWidth: -1
                    fillGradient: RadialGradient {
                        centerX: 56 * look.u
                        centerY: 70 * look.u
                        centerRadius: 80 * look.u
                        focalX: centerX
                        focalY: centerY
                        GradientStop { position: 0.0; color: Qt.rgba(1, 0.85, 0.45, 0.0) }
                        GradientStop { position: 1.0; color: Qt.rgba(0.35, 0.2, 0.02, 0.45) }
                    }

                    PathRectangle { width: meter.width; height: meter.height; radius: 2 * look.u }
                }
            }

            // The scale: a black arc, red past nought, all of it inside the
            // dial's window -- forty-five degrees either way of upright.
            Shape {
                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeColor: "#2a1f12"
                    strokeWidth: Math.max(1, 1.5 * look.u)
                    fillColor: "transparent"

                    PathAngleArc {
                        centerX: 56 * look.u
                        centerY: 112 * look.u
                        radiusX: 70 * look.u
                        radiusY: 70 * look.u
                        startAngle: -135
                        sweepAngle: 65
                    }
                }

                ShapePath {
                    strokeColor: "#c8281c"
                    strokeWidth: Math.max(2, 4 * look.u)
                    fillColor: "transparent"

                    PathAngleArc {
                        centerX: 56 * look.u
                        centerY: 112 * look.u
                        radiusX: 68.5 * look.u
                        radiusY: 68.5 * look.u
                        startAngle: -70
                        sweepAngle: 25
                    }
                }
            }

            Repeater {
                model: 11

                Rectangle {
                    required property int index

                    x: 56 * look.u - width / 2
                    y: (112 - 74) * look.u
                    width: Math.max(1, 1.5 * look.u)
                    height: (index % 2 === 0 ? 9 : 5) * look.u
                    antialiasing: true
                    color: index > 7 ? "#c8281c" : "#2a1f12"
                    transform: Rotation {
                        origin.x: width / 2
                        origin.y: 74 * look.u
                        angle: -45 + index * 9
                    }
                }
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 60 * look.u
                text: "VU"
                color: "#2a1f12"
                font.family: "Georgia"
                font.bold: true
                font.pixelSize: Math.round(14 * look.u)
            }

            // The needle, and its shadow on the dial behind it, with a
            // meter's ballistics: it takes a moment to get where the sound
            // is, and the same to fall back. Inside the dial's window: at
            // full swing the needle's tip would reach past its edge.
            Item {
                anchors.fill: parent
                clip: true

                Repeater {
                    model: 2

                    Rectangle {
                        required property int index

                        x: (56 + (index === 0 ? 3 : 0)) * look.u - width / 2
                        y: (112 - 78 + (index === 0 ? 4 : 0)) * look.u
                        width: Math.max(1, 1.6 * look.u)
                        height: 78 * look.u
                        antialiasing: true
                        color: index === 0 ? Qt.rgba(0, 0, 0, 0.25) : "#16110a"
                        transform: Rotation {
                            id: swing

                            origin.x: width / 2
                            origin.y: 78 * look.u
                            angle: meter.angle

                            Behavior on angle {
                                NumberAnimation { duration: 300; easing.type: Easing.OutQuad }
                            }
                        }
                    }
                }
            }

            // The cover over the needle's pivot.
            Rectangle {
                x: 40 * look.u
                y: 106 * look.u
                width: 32 * look.u
                height: 14 * look.u
                radius: 3 * look.u
                color: "#1b1712"
            }

            // The glass over it.
            Shape {
                anchors.fill: parent

                ShapePath {
                    strokeWidth: -1
                    fillGradient: LinearGradient {
                        x1: 0
                        y1: 0
                        x2: meter.width
                        y2: meter.height
                        GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.35) }
                        GradientStop { position: 0.45; color: Qt.rgba(1, 1, 1, 0.06) }
                        GradientStop { position: 0.46; color: "transparent" }
                    }

                    startX: 0
                    startY: 0
                    PathLine { x: meter.width; y: 0 }
                    PathLine { x: 0; y: meter.height * 0.75 }
                    PathLine { x: 0; y: 0 }
                }
            }
        }

        Meter {
            x: dial.width - 250 * look.u
            y: (dial.height - height) / 2
            level: look.hearing ? 0.85 * look.rhythm.bass + 0.35 * look.rhythm.mid : 0
        }

        Meter {
            x: dial.width - 128 * look.u
            y: (dial.height - height) / 2
            level: look.hearing ? 0.6 * look.rhythm.mid + 0.55 * look.rhythm.treble + 0.2 * look.rhythm.bass : 0
        }

        // Set into the plate, so its top edge is in shade.
        Rectangle {
            anchors.fill: parent
            radius: 4 * look.u
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.7) }
                GradientStop { position: 0.09; color: "transparent" }
                GradientStop { position: 0.95; color: "transparent" }
                GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.08) }
            }
        }

        // The glass itself: one broad, soft reflection.
        Shape {
            anchors.fill: parent

            ShapePath {
                strokeWidth: -1
                fillGradient: LinearGradient {
                    x1: 0
                    y1: 0
                    x2: 0
                    y2: dial.height * 0.5
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.13) }
                    GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
                }

                startX: 0
                startY: 0
                PathLine { x: dial.width * 0.55; y: 0 }
                PathLine { x: dial.width * 0.35; y: dial.height }
                PathLine { x: 0; y: dial.height }
                PathLine { x: 0; y: 0 }
            }
        }
    }

    // --- the lower half ------------------------------------------------------

    // Engraved: dark letters with a lit lip below them, cut into the metal.
    component Engraved: Item {
        id: engraved

        property string text: ""
        property real size: 14
        property real spacing: 3
        property bool bold: false

        height: face.implicitHeight

        Text {
            y: Math.max(1, look.u)
            width: parent.width
            text: engraved.text
            elide: Text.ElideRight
            color: Qt.rgba(1, 1, 1, 0.75)
            font: face.font
        }

        Text {
            id: face

            width: parent.width
            text: engraved.text
            elide: Text.ElideRight
            color: "#2c2f34"
            font.family: "Bahnschrift"
            font.pixelSize: Math.round(engraved.size * look.u)
            font.letterSpacing: engraved.spacing * look.u
            font.weight: engraved.bold ? Font.DemiBold : Font.Normal
        }
    }

    readonly property real lowerX: look.p.dialX

    Engraved {
        x: look.lowerX
        y: 228 * look.u
        width: 340 * look.u
        text: look.card !== null ? look.card.title.toUpperCase() : ""
        size: 24
        spacing: 5
        bold: true
    }

    Engraved {
        x: look.lowerX
        y: 262 * look.u
        width: 340 * look.u
        text: (look.card !== null && look.card.artist !== "" ? look.card.artist.toUpperCase() + "  ·  " : "")
              + "STEREO RECEIVER"
        size: 11
        spacing: 3
    }

    // The power lamp: a red lens, glowing while the music plays.
    Shape {
        x: look.lowerX + 1 * look.u - 12 * look.u
        y: 290 * look.u - 12 * look.u
        width: 36 * look.u
        height: 36 * look.u
        opacity: look.playing ? 1 : 0

        Behavior on opacity {
            NumberAnimation { duration: 600 }
        }

        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: 18 * look.u
                centerY: 18 * look.u
                centerRadius: 18 * look.u
                focalX: centerX
                focalY: centerY
                GradientStop { position: 0.0; color: Qt.rgba(1, 0.25, 0.1, 0.7) }
                GradientStop { position: 1.0; color: Qt.rgba(1, 0.25, 0.1, 0) }
            }

            PathAngleArc {
                centerX: 18 * look.u
                centerY: 18 * look.u
                radiusX: 18 * look.u
                radiusY: 18 * look.u
                startAngle: 0
                sweepAngle: 360
            }
        }
    }

    Rectangle {
        x: look.lowerX + 1 * look.u
        y: 290 * look.u
        width: 12 * look.u
        height: width
        radius: width / 2
        gradient: Gradient {
            GradientStop { position: 0.0; color: look.playing ? "#ffb0a0" : "#8a4a40" }
            GradientStop { position: 0.5; color: look.playing ? "#ff3420" : "#5a1d18" }
            GradientStop { position: 1.0; color: look.playing ? "#9a1404" : "#3a100c" }
        }
    }

    Engraved {
        x: look.lowerX + 20 * look.u
        y: 288 * look.u
        width: 100 * look.u
        text: "POWER"
        size: 11
        spacing: 3
    }

    // --- the knobs: spun aluminium caps on knurled skirts ---------------------

    component Knob: Item {
        id: knob

        property real d: 62
        property real turn: 0
        property string label: ""
        readonly property real side: knob.d * look.u

        width: knob.side
        height: knob.side

        // The shadow it throws down and to the right, away from the lamp.
        Rectangle {
            id: disc

            anchors.fill: parent
            radius: width / 2
            color: "black"
            visible: false
        }

        MultiEffect {
            anchors.fill: parent
            source: disc
            shadowEnabled: true
            shadowColor: "black"
            shadowBlur: 0.8
            shadowOpacity: 0.55
            shadowHorizontalOffset: knob.side * 0.06
            shadowVerticalOffset: knob.side * 0.1
            autoPaddingEnabled: true
            opacity: 0.9
        }

        // The knurled skirt.
        Rectangle {
            anchors.fill: parent
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#4a4d52" }
                GradientStop { position: 1.0; color: "#17181a" }
            }
        }

        Repeater {
            model: 48

            Rectangle {
                required property int index

                x: knob.side / 2 - width / 2
                y: 1
                width: Math.max(1, 1.2 * look.u)
                height: knob.side * 0.08
                antialiasing: true
                color: Qt.rgba(1, 1, 1, 0.22 * (0.4 + 0.6 * Math.max(0, Math.cos((index / 48 * 360 + 45) * Math.PI / 180))))
                transform: Rotation {
                    origin.x: width / 2
                    origin.y: knob.side / 2 - 1
                    angle: index * 7.5
                }
            }
        }

        // The cap: spun metal shines in a fan round its centre.
        Shape {
            anchors.centerIn: parent
            width: knob.side * 0.8
            height: width
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: Qt.rgba(1, 1, 1, 0.6)
                strokeWidth: 1
                fillGradient: ConicalGradient {
                    centerX: knob.side * 0.4
                    centerY: knob.side * 0.4
                    angle: 30
                    GradientStop { position: 0.0; color: "#f5f6f7" }
                    GradientStop { position: 0.12; color: "#9da1a7" }
                    GradientStop { position: 0.25; color: "#e8eaec" }
                    GradientStop { position: 0.38; color: "#8e9298" }
                    GradientStop { position: 0.5; color: "#f5f6f7" }
                    GradientStop { position: 0.62; color: "#9da1a7" }
                    GradientStop { position: 0.75; color: "#e8eaec" }
                    GradientStop { position: 0.88; color: "#8e9298" }
                    GradientStop { position: 1.0; color: "#f5f6f7" }
                }

                PathAngleArc {
                    centerX: knob.side * 0.4
                    centerY: knob.side * 0.4
                    radiusX: knob.side * 0.4 - 0.5
                    radiusY: knob.side * 0.4 - 0.5
                    startAngle: 0
                    sweepAngle: 360
                }
            }
        }

        // Where the lamp catches the dome.
        Shape {
            anchors.fill: parent

            ShapePath {
                strokeWidth: -1
                fillGradient: RadialGradient {
                    centerX: knob.side * 0.38
                    centerY: knob.side * 0.34
                    centerRadius: knob.side * 0.28
                    focalX: centerX
                    focalY: centerY
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.55) }
                    GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0) }
                }

                PathAngleArc {
                    centerX: knob.side / 2
                    centerY: knob.side / 2
                    radiusX: knob.side * 0.4
                    radiusY: knob.side * 0.4
                    startAngle: 0
                    sweepAngle: 360
                }
            }
        }

        // The pointer: a groove cut into the cap.
        Item {
            anchors.fill: parent
            rotation: knob.turn

            Behavior on rotation {
                NumberAnimation { duration: 900; easing.type: Easing.InOutQuad }
            }

            Rectangle {
                x: knob.side / 2 - width / 2
                y: knob.side * 0.14
                width: Math.max(2, 3 * look.u)
                height: knob.side * 0.2
                radius: width / 2
                color: "#2a2c30"
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: knob.side + 10 * look.u
            text: knob.label
            color: "#3a3d42"
            font.family: "Bahnschrift"
            font.pixelSize: Math.round(10 * look.u)
            font.letterSpacing: 2 * look.u
        }
    }

    readonly property real knobsX: look.p.cheek + 402 * look.u

    Knob { x: look.knobsX; y: 232 * look.u; label: "BASS"; turn: 30 }
    Knob { x: look.knobsX + 84 * look.u; y: 232 * look.u; label: "TREBLE"; turn: -25 }
    Knob { x: look.knobsX + 168 * look.u; y: 232 * look.u; label: "BALANCE"; turn: 0 }
    Knob { x: look.knobsX + 252 * look.u; y: 232 * look.u; label: "VOLUME"; turn: 60 }

    // The tuning knob, turned as far as the pointer has gone.
    Knob {
        x: look.p.dialX + look.p.dialW - side
        y: 214 * look.u
        d: 100
        label: "TUNING"
        turn: -135 + 270 * look.progress
    }
}
