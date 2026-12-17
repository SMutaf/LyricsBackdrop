import QtQuick
import QtQuick.Shapes

import lw.view

// The spectrum drawn as a small desktop device: a graphite body with three
// knobs, bass, mid and treble, whose rings of light and pointers follow
// those parts of the sound, and a black glass board of round lamps showing
// the spectrum, lit from the first colour at the floor to the second at the
// top, with a lamp held over each column at its last height. The whole
// board burns a little brighter on the kick, and the lamp by its name
// blinks with it.
//
// It is as tall as it is asked and 2.8 times that across, and everything on
// it is in units of its height, so it is the same device at any size.
//
// The levels are the row's own, already risen and fallen as the theme asks;
// this only draws them. Without shaders the board is the plain bars under
// it, lit in the same colours.
Item {
    id: device

    property var levels: []
    property var peaks: []
    property bool peaksShown: true
    property color color: "#ffd23f"
    property color colorTo: "#c06bff"

    // The wallpaper's colour, for sitting on the desktop as a blended card
    // does: its shadow in the wallpaper's darkest tone, the room's light
    // on it from the top. Transparent where there is none to read.
    property color wallpaper: "transparent"
    readonly property bool blending: device.wallpaper.a > 0
    readonly property real wallHue: Math.max(0, device.wallpaper.hslHue)
    readonly property real wallSaturation: device.wallpaper.hslSaturation
    // The same tones as LyricCard's.
    readonly property color shadowTone: device.blending
                                        ? Qt.hsla(device.wallHue, Math.min(0.7, device.wallSaturation + 0.15), 0.08, 1)
                                        : "black"
    readonly property color roomLight: device.blending
                                       ? Qt.hsla(device.wallHue, Math.min(0.85, device.wallSaturation + 0.2), 0.68, 1)
                                       : "transparent"

    readonly property real u: height / 200
    implicitWidth: height * 2.8

    readonly property bool shaders: Renderer.allowed
                                    && GraphicsInfo.api !== GraphicsInfo.Unknown
                                    && GraphicsInfo.api !== GraphicsInfo.Software
                                    && GraphicsInfo.api !== GraphicsInfo.Null

    // Columns: as many as there are levels, but never so many that a lamp
    // is too small to be one. More than that are taken in groups.
    readonly property int columns: Math.max(1, Math.min(48, device.levels.length))
    readonly property int rows: 12

    function bandOf(list, i) {
        const n = list.length;
        if (n === 0) {
            return 0;
        }
        const from = Math.floor(i * n / device.columns);
        const to = Math.max(from + 1, Math.floor((i + 1) * n / device.columns));
        let most = 0;
        for (let k = from; k < to && k < n; ++k) {
            most = Math.max(most, list[k]);
        }
        // Each bar comes already measured against its own loudest, so it
        // spends most of its time near the top; a board of lamps that is
        // always nearly full says nothing. Bent down, the quiet bars sink
        // and only the loud ones reach the top.
        return Math.pow(Math.max(0, Math.min(1, most)), 2.2);
    }
    function meanOf(from, to) {
        const n = device.levels.length;
        if (n === 0) {
            return 0;
        }
        const a = Math.floor(from * n);
        const b = Math.max(a + 1, Math.floor(to * n));
        let sum = 0;
        for (let k = a; k < b && k < n; ++k) {
            sum += device.levels[k];
        }
        return sum / (b - a);
    }

    readonly property real bass: device.meanOf(0, 0.18)
    readonly property real mid: device.meanOf(0.18, 0.6)
    readonly property real treble: device.meanOf(0.6, 1)
    // The kick, as near as the bars tell it: the bass, only when it is high.
    readonly property real kick: Math.max(0, Math.min(1, (device.bass - 0.45) / 0.45))

    // The colours up the board: the first, then round the wheel the short
    // way to the second, so yellow to violet passes orange and pink.
    function between(a, b, t) {
        if (a.hslSaturation < 0.05 || b.hslSaturation < 0.05) {
            return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1);
        }
        let gap = b.hslHue - a.hslHue;
        gap -= Math.round(gap);
        let hue = a.hslHue + gap * t;
        hue -= Math.floor(hue);
        return Qt.hsla(hue,
                       a.hslSaturation + (b.hslSaturation - a.hslSaturation) * t,
                       a.hslLightness + (b.hslLightness - a.hslLightness) * t, 1);
    }
    readonly property color stop1: device.between(device.color, device.colorTo, 0.33)
    readonly property color stop2: device.between(device.color, device.colorTo, 0.66)

    // The cards' own shadow, where there are shaders to blur it with.
    CardShadow {
        anchors.fill: parent
        visible: device.shaders
        radius: 22 * device.u
        tone: device.shadowTone
        amount: 0.6
        blending: device.blending
    }
    SoftShadow {
        anchors.fill: parent
        visible: !device.shaders
        strength: 0.35
        spread: 0.05
        drop: 0.03
        corner: 0.04
    }

    // Body: graphite, a hairline of light along the top edge.
    Rectangle {
        id: body
        anchors.fill: parent
        radius: 22 * device.u
        antialiasing: true
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#2a2c33" }
            GradientStop { position: 0.08; color: "#1d1f24" }
            GradientStop { position: 1.0; color: "#121317" }
        }
        border.color: "#34363e"
        border.width: Math.max(1, device.u)
    }
    // Blended: the room's light falling on it from the top and fading
    // down, and a little shade gathering at its foot, as on the cards.
    Rectangle {
        anchors.fill: parent
        radius: body.radius
        antialiasing: true
        visible: device.blending
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(device.roomLight.r, device.roomLight.g, device.roomLight.b, 0.22) }
            GradientStop { position: 0.5; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(device.shadowTone.r, device.shadowTone.g, device.shadowTone.b, 0.14) }
        }
    }
    // And the edge that faces the light, catching it.
    Rectangle {
        x: body.radius
        y: 1
        width: parent.width - body.radius * 2
        height: Math.max(1, device.u)
        color: "#ffffff"
        opacity: device.blending ? 0.4 : 0.18
    }

    Text {
        id: brand
        x: 26 * device.u
        y: 14 * device.u
        text: "SPECTRUM"
        font.family: "Oswald"
        font.pixelSize: Math.max(6, 11 * device.u)
        font.letterSpacing: 2.5 * device.u
        color: "#8a8d96"
    }
    Rectangle {
        x: brand.x + brand.width + 8 * device.u
        y: brand.y + (brand.height - height) / 2
        width: 6 * device.u
        height: width
        radius: width / 2
        color: Qt.rgba(1.0, 0.35 + 0.3 * device.kick, 0.45, 0.35 + 0.65 * device.kick)
    }

    Column {
        x: 22 * device.u
        y: 36 * device.u
        spacing: 6 * device.u

        Knob { label: "BASS"; level: device.bass; ring: device.color }
        Knob { label: "MID"; level: device.mid; ring: device.stop1 }
        Knob { label: "TREB"; level: device.treble; ring: device.colorTo }
    }

    // The board.
    Rectangle {
        id: glass
        x: 150 * device.u
        y: 16 * device.u
        width: parent.width - x - 16 * device.u
        height: parent.height - 32 * device.u
        radius: 12 * device.u
        color: "#050507"
        border.color: "#000000"
        border.width: Math.max(1, 2 * device.u)

        // What lights the lamps: the bars and the held peaks.
        Item {
            id: bars
            x: 10 * device.u
            y: 10 * device.u
            width: glass.width - 20 * device.u
            height: glass.height - 20 * device.u
            readonly property real cw: width / device.columns
            readonly property real ch: height / device.rows

            Repeater {
                model: device.columns

                Item {
                    required property int index
                    readonly property real level: device.bandOf(device.levels, index)
                    readonly property real peak: device.bandOf(device.peaks, index)
                    readonly property int lit: Math.round(Math.max(0, Math.min(1, level)) * device.rows)
                    readonly property int peakRow: Math.min(device.rows - 1, Math.round(Math.max(0, peak) * device.rows))

                    x: index * bars.cw
                    width: bars.cw
                    height: bars.height

                    Item {
                        anchors.bottom: parent.bottom
                        width: device.shaders ? parent.width : parent.width * 0.7
                        anchors.horizontalCenter: parent.horizontalCenter
                        height: parent.lit * bars.ch
                        clip: true
                        Rectangle {
                            anchors.bottom: parent.bottom
                            width: parent.width
                            height: bars.height
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: device.colorTo }
                                GradientStop { position: 0.35; color: device.stop2 }
                                GradientStop { position: 0.7; color: device.stop1 }
                                GradientStop { position: 1.0; color: device.color }
                            }
                        }
                    }
                    Rectangle {
                        visible: device.peaksShown && parent.peakRow > parent.lit && parent.peak > 0.08
                        y: bars.height - (parent.peakRow + 1) * bars.ch
                        width: parent.width
                        height: bars.ch
                        color: Qt.tint(device.colorTo, Qt.rgba(1, 1, 1, 0.6))
                    }
                }
            }
        }
        ShaderEffectSource {
            id: barsTexture
            anchors.fill: bars
            sourceItem: device.shaders ? bars : null
            hideSource: device.shaders
            visible: false
        }
        ShaderEffect {
            anchors.fill: bars
            visible: device.shaders
            property variant source: barsTexture
            property size size: Qt.size(width, height)
            property point grid: Qt.point(device.columns, device.rows)
            property real lamp: 0.78
            property real boost: device.kick
            property color off: Qt.rgba(0.16, 0.15, 0.2, 0.9)
            fragmentShader: device.shaders ? "qrc:/lw/view/led_board.frag.qsb" : ""
        }

        // The glass over it catches a little light.
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.07) }
                GradientStop { position: 0.45; color: Qt.rgba(1, 1, 1, 0.015) }
                GradientStop { position: 0.46; color: "transparent" }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }
    }

    // A knob with a ring of light round it showing its level.
    component Knob: Item {
        id: knob
        property string label
        property real level: 0
        property color ring: "#ffb347"

        readonly property real unit: device.u
        readonly property real d: 38 * unit
        readonly property real shown: Math.max(0, Math.min(1, knob.level * 1.15))

        width: 110 * unit
        height: 44 * unit

        Shape {
            width: knob.d + 8 * knob.unit
            height: width
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: "#2c2e36"
                strokeWidth: 3 * knob.unit
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: (knob.d + 8 * knob.unit) / 2; centerY: centerX
                    radiusX: knob.d / 2 + knob.unit; radiusY: radiusX
                    startAngle: 135; sweepAngle: 270
                }
            }
            ShapePath {
                strokeColor: knob.ring
                strokeWidth: 3 * knob.unit
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: (knob.d + 8 * knob.unit) / 2; centerY: centerX
                    radiusX: knob.d / 2 + knob.unit; radiusY: radiusX
                    startAngle: 135; sweepAngle: Math.max(1, 270 * knob.shown)
                }
            }
        }
        Rectangle {
            x: 8 * knob.unit
            y: x
            width: knob.d - 8 * knob.unit
            height: width
            radius: width / 2
            antialiasing: true
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#4a4d57" }
                GradientStop { position: 1.0; color: "#17181c" }
            }
            border.color: "#0b0b0d"
            border.width: Math.max(1, knob.unit)
            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.72
                height: width
                radius: width / 2
                antialiasing: true
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#30323a" }
                    GradientStop { position: 1.0; color: "#1f2026" }
                }
            }
            Item {
                anchors.fill: parent
                rotation: -135 + 270 * knob.shown
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * 0.1
                    width: Math.max(1.5, 2.2 * knob.unit)
                    height: parent.height * 0.24
                    radius: width / 2
                    antialiasing: true
                    color: "#f2f2f2"
                }
            }
        }
        Text {
            x: knob.d + 16 * knob.unit
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -2 * knob.unit
            text: knob.label
            font.family: "Oswald"
            font.pixelSize: Math.max(6, 11 * knob.unit)
            font.letterSpacing: 1.5 * knob.unit
            color: "#9a9da6"
        }
    }
}
