import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs

// The front of a 1970s stereo receiver: brushed aluminium between walnut
// cheeks.
//
// Most of its top is the tuning dial, a long window of dark glass lit from
// behind, and the words glow in it as the station would. Along its foot runs
// the frequency scale, and the red pointer travels along it as the song
// goes. At the dial's right end two VU meters, backlit warm, swing to the
// music with a meter's own slow, damped swing. Below: the song's name set
// like the model's name, the singer, a power lamp, four small knobs and the
// big tuning knob, which has turned as far as the pointer has travelled.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("hifi", look.width, look.height)
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property var rhythm: look.card !== null ? look.card.rhythm : null
    readonly property bool hearing: look.rhythm !== null && look.rhythm.active && look.playing
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0
    readonly property rect words: Specs.wordsArea("hifi", look.w, look.h)

    // --- the faceplate -----------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#e2e2de" }
            GradientStop { position: 0.55; color: "#c9c9c5" }
            GradientStop { position: 1.0; color: "#adada9" }
        }
    }

    // The brushing: fine horizontal lines, light and dark by turns.
    Column {
        anchors.fill: parent

        Repeater {
            model: Math.ceil(look.h / 2)

            Rectangle {
                required property int index

                width: look.w
                height: 2
                color: index % 3 === 0 ? Qt.rgba(1, 1, 1, 0.07)
                                       : (index % 3 === 1 ? Qt.rgba(0, 0, 0, 0.035) : "transparent")
            }
        }
    }

    // The walnut cheeks.
    Repeater {
        model: 2

        Rectangle {
            required property int index

            x: index === 0 ? 0 : look.w - look.p.cheek
            width: look.p.cheek
            height: look.h
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: index === 0 ? "#3a2112" : "#5c3820" }
                GradientStop { position: 1.0; color: index === 0 ? "#5c3820" : "#3a2112" }
            }

            Repeater {
                model: 7

                Rectangle {
                    required property int index

                    x: look.p.cheek * (0.12 + index * 0.12)
                    width: Math.max(1, look.p.cheek * 0.03)
                    height: look.h
                    color: Qt.rgba(0.1, 0.05, 0.02, 0.25)
                }
            }
        }
    }

    // --- the dial ----------------------------------------------------------

    Rectangle {
        x: look.p.dialX - look.h * 0.012
        y: look.p.dialY - look.h * 0.012
        width: look.p.dialW + look.h * 0.024
        height: look.p.dialH + look.h * 0.024
        radius: look.h * 0.02
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#7c7c78" }
            GradientStop { position: 1.0; color: "#f0f0ec" }
        }
    }

    Rectangle {
        x: look.p.dialX
        y: look.p.dialY
        width: look.p.dialW
        height: look.p.dialH
        radius: look.h * 0.012
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#08110f" }
            GradientStop { position: 0.6; color: "#0d2026" }
            GradientStop { position: 1.0; color: "#0a1519" }
        }
    }

    // The lamp behind the glass, strongest in the middle of the scale.
    Rectangle {
        x: look.p.dialX
        y: look.p.dialY
        width: look.words.x + look.words.width - look.p.dialX + look.h * 0.04
        height: look.p.dialH
        opacity: look.playing ? 1.0 : 0.6
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 0.5; color: Qt.rgba(0.25, 0.6, 0.75, 0.16) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // The frequency scale along its foot.
    Item {
        id: scale

        x: look.words.x
        width: look.words.width
        y: look.p.dialY + look.p.dialH - look.h * 0.11
        height: look.h * 0.08

        Rectangle {
            width: parent.width
            height: 1
            color: Qt.rgba(0.6, 0.85, 1, 0.45)
        }

        Repeater {
            model: 41

            Rectangle {
                required property int index

                x: scale.width * index / 40
                width: 1
                height: index % 4 === 0 ? look.h * 0.025 : look.h * 0.012
                color: Qt.rgba(0.6, 0.85, 1, 0.45)
            }
        }

        Repeater {
            model: ["88", "92", "96", "100", "104", "108"]

            Text {
                required property string modelData
                required property int index

                x: scale.width * index / 5 - width / 2
                y: look.h * 0.03
                text: modelData
                color: Qt.rgba(0.6, 0.85, 1, 0.6)
                font.family: "Bahnschrift"
                font.pixelSize: Math.round(look.h * 0.032)
            }
        }

        // The pointer.
        Rectangle {
            x: scale.width * look.progress - width / 2
            y: -look.h * 0.04
            width: Math.max(2, Math.round(look.h * 0.008))
            height: look.h * 0.1
            color: "#ff4a36"

            Behavior on x {
                NumberAnimation { duration: 900; easing.type: Easing.InOutQuad }
            }

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 5
                height: parent.height
                color: Qt.rgba(1, 0.3, 0.2, 0.15)
            }
        }
    }

    Text {
        x: look.words.x
        y: look.p.dialY + look.h * 0.02
        text: "STEREO"
        color: look.playing ? "#ffb64a" : Qt.rgba(1, 0.75, 0.3, 0.18)
        font.family: "Bahnschrift"
        font.pixelSize: Math.round(look.h * 0.028)
        font.letterSpacing: look.h * 0.006
    }

    // --- the meters ----------------------------------------------------------

    component Meter: Item {
        id: meter

        // From nothing to full, before the needle's swing.
        property real level: 0

        // The needle's angle: rest at the left pin, full at the right.
        readonly property real angle: -52 + 100 * Math.max(0, Math.min(1.04, meter.level))

        readonly property real pivotX: width / 2
        readonly property real pivotY: height * 1.02
        readonly property real reach: height * 0.78

        clip: true

        Rectangle {
            anchors.fill: parent
            radius: look.h * 0.008
            gradient: Gradient {
                GradientStop { position: 0.0; color: look.playing ? "#f9e7ad" : "#d9cfb3" }
                GradientStop { position: 1.0; color: look.playing ? "#e5c062" : "#b8ad8f" }
            }
        }

        // The scale: a black arc, red past nought.
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: "#2a1f10"
                strokeWidth: Math.max(1, look.h * 0.005)
                fillColor: "transparent"

                PathAngleArc {
                    centerX: meter.pivotX
                    centerY: meter.pivotY
                    radiusX: meter.reach * 0.92
                    radiusY: meter.reach * 0.92
                    startAngle: -90 - 50
                    sweepAngle: 68
                }
            }

            ShapePath {
                strokeColor: "#c4281c"
                strokeWidth: Math.max(2, look.h * 0.012)
                fillColor: "transparent"

                PathAngleArc {
                    centerX: meter.pivotX
                    centerY: meter.pivotY
                    radiusX: meter.reach * 0.92
                    radiusY: meter.reach * 0.92
                    startAngle: -90 + 18
                    sweepAngle: 32
                }
            }
        }

        Repeater {
            // Where a VU meter's marks fall, from -20 to +3.
            model: [
                { a: -50, t: "20" }, { a: -30, t: "10" }, { a: -20, t: "7" }, { a: -12, t: "5" },
                { a: -2, t: "3" }, { a: 8, t: "" }, { a: 18, t: "0" }, { a: 34, t: "" }, { a: 50, t: "3" }
            ]

            Item {
                required property var modelData

                x: meter.pivotX
                y: meter.pivotY
                rotation: modelData.a

                Rectangle {
                    x: -width / 2
                    y: -meter.reach * 0.98
                    width: Math.max(1, look.h * 0.004)
                    height: meter.reach * 0.09
                    color: modelData.a > 15 ? "#c4281c" : "#2a1f10"
                }

                Text {
                    x: -width / 2
                    y: -meter.reach * 1.12
                    text: modelData.t
                    color: modelData.a > 15 ? "#c4281c" : "#2a1f10"
                    font.family: "Bahnschrift"
                    font.pixelSize: Math.round(look.h * 0.026)
                }
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: meter.height * 0.5
            text: "VU"
            color: "#2a1f10"
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
            font.pixelSize: Math.round(look.h * 0.04)
        }

        // The needle, with a meter's ballistics: it takes a moment to get
        // where the sound is, and the same to fall back.
        Item {
            x: meter.pivotX
            y: meter.pivotY
            rotation: meter.angle

            Behavior on rotation {
                NumberAnimation { duration: 300; easing.type: Easing.OutQuad }
            }

            Rectangle {
                x: -width / 2
                y: -meter.reach
                width: Math.max(1.5, look.h * 0.006)
                height: meter.reach
                antialiasing: true
                color: "#161210"
            }
        }

        // The glass over it.
        Rectangle {
            anchors.fill: parent
            radius: look.h * 0.008
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.22) }
                GradientStop { position: 0.35; color: "transparent" }
                GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.18) }
            }
        }
    }

    Row {
        x: look.p.dialX + look.p.dialW - width - look.h * 0.04
        y: look.p.dialY + (look.p.dialH - height) / 2
        spacing: look.h * 0.04

        Meter {
            width: look.h * 0.29
            height: look.h * 0.3
            level: look.hearing ? 0.85 * look.rhythm.bass + 0.35 * look.rhythm.mid : 0
        }

        Meter {
            width: look.h * 0.29
            height: look.h * 0.3
            level: look.hearing ? 0.6 * look.rhythm.mid + 0.55 * look.rhythm.treble + 0.2 * look.rhythm.bass : 0
        }
    }

    // --- the lower half ------------------------------------------------------

    readonly property real lowerY: look.p.dialY + look.p.dialH + look.h * 0.1

    Column {
        x: look.p.dialX
        y: look.lowerY
        width: look.w * 0.36
        spacing: look.h * 0.02

        Text {
            width: parent.width
            text: look.card !== null ? look.card.title.toUpperCase() : ""
            elide: Text.ElideRight
            color: "#262624"
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
            font.pixelSize: Math.round(look.h * 0.07)
            font.letterSpacing: look.h * 0.012
        }

        Text {
            width: parent.width
            text: (look.card !== null && look.card.artist !== "" ? look.card.artist.toUpperCase() + "   ·   " : "")
                  + "STEREO RECEIVER"
            elide: Text.ElideRight
            color: "#55554f"
            font.family: "Bahnschrift"
            font.pixelSize: Math.round(look.h * 0.032)
            font.letterSpacing: look.h * 0.008
        }

        Row {
            spacing: look.h * 0.02

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: look.h * 0.03
                height: width
                radius: width / 2
                color: look.playing ? "#ff3b2a" : "#5a1d18"
                border.width: 1
                border.color: Qt.rgba(0, 0, 0, 0.4)
            }

            Text {
                text: "POWER"
                color: "#55554f"
                font.family: "Bahnschrift"
                font.pixelSize: Math.round(look.h * 0.028)
                font.letterSpacing: look.h * 0.006
            }
        }
    }

    component Knob: Item {
        property real side: look.h * 0.17
        property real turn: 0
        property string label: ""

        width: side
        height: side + look.h * 0.06

        Rectangle {
            width: parent.side
            height: width
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#f4f4f1" }
                GradientStop { position: 1.0; color: "#8f8f8b" }
            }
            border.width: 1
            border.color: "#5f5f5b"

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.78
                height: width
                radius: width / 2
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#d6d6d2" }
                    GradientStop { position: 1.0; color: "#b0b0ac" }
                }
            }

            Item {
                anchors.fill: parent
                rotation: parent.parent.turn

                Behavior on rotation {
                    NumberAnimation { duration: 900; easing.type: Easing.InOutQuad }
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: parent.height * 0.12
                    width: Math.max(2, parent.width * 0.05)
                    height: parent.height * 0.24
                    color: "#2a2a28"
                }
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: parent.side + look.h * 0.015
            text: parent.label
            color: "#55554f"
            font.family: "Bahnschrift"
            font.pixelSize: Math.round(look.h * 0.026)
            font.letterSpacing: look.h * 0.005
        }
    }

    Row {
        x: look.w * 0.43
        y: look.lowerY + look.h * 0.02
        spacing: look.h * 0.07

        Knob { label: "BASS"; turn: 30 }
        Knob { label: "TREBLE"; turn: -25 }
        Knob { label: "BALANCE"; turn: 0 }
        Knob { label: "VOLUME"; turn: 55 }
    }

    // The tuning knob, turned as far as the pointer has gone.
    Knob {
        x: look.p.dialX + look.p.dialW - side
        y: look.lowerY - look.h * 0.03
        side: look.h * 0.27
        label: "TUNING"
        turn: -135 + 270 * look.progress
    }
}
