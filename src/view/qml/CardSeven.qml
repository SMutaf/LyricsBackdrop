import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs

// Seven-inch single: a 45 slid half out of its picture sleeve, straight onto
// the wallpaper with no card round it. The sleeve is the cover, the singer and
// the song set small in its corner and the record inside just showing through
// the paper as a ring; the record's label is in the cover's colour with the
// same two set round it, and a yellow adapter in its big hole. It turns while
// the song plays, the light on its grooves staying where it is. The words are
// under the two of them.
CardPlate {
    id: look

    look: "seven"

    readonly property color label: look.inked(0.6, 0.55, "#d5465a")
    readonly property real shaded: look.card !== null ? look.card.shadow : 0.6

    property real turn: 0
    FrameAnimation {
        running: look.playing
        // Forty-five turns a minute.
        onTriggered: look.turn = (look.turn + Math.min(0.1, Math.max(0, frameTime)) * 270) % 360
    }

    // --- the record ------------------------------------------------------------

    Item {
        id: record

        x: look.at(408)
        y: look.at(4)
        width: look.at(512)
        height: width

        CardEdge {
            anchors.fill: parent
            radius: width / 2
            outside: true
            blur: 24 * look.u
            down: 15 * look.u
            tone: Qt.rgba(0.02, 0.05, 0.12, 0.8 * look.shaded)
        }
        ShaderEffect {
            anchors.fill: parent

            readonly property size size: Qt.size(width, height)
            property real inner: 0.43
            property color tone: "#96aac8"

            fragmentShader: "qrc:/lw/view/card_disc.frag.qsb"
        }

        Item {
            id: middle

            anchors.centerIn: parent
            width: look.at(220)
            height: width
            rotation: look.turn

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: look.label
                antialiasing: true
            }
            Rectangle {
                anchors.centerIn: parent
                width: look.at(208)
                height: width
                radius: width / 2
                color: "transparent"
                border.width: look.px(1.2)
                border.color: "#ffe0b8"
                opacity: 0.7
                antialiasing: true
            }
            Rectangle {
                anchors.centerIn: parent
                width: look.at(104)
                height: width
                radius: width / 2
                color: Qt.darker(look.label, 1.14)
                antialiasing: true
            }

            Item {
                anchors.centerIn: parent
                rotation: 24

                CardArc {
                    radius: 84 * look.u
                    most: 190
                    text: look.capitals(look.artist !== "" ? look.artist : look.title)
                    color: "#fff3dc"
                    spaced: 1.6 * look.u
                    font.family: "Oswald"
                    font.weight: Font.DemiBold
                    font.pixelSize: look.pt(20)
                }
                CardArc {
                    radius: 94 * look.u
                    most: 130
                    under: true
                    text: look.artist !== "" ? look.title : ""
                    color: "#fff3dc"
                    spaced: look.u
                    font.family: "Oswald"
                    font.pixelSize: look.pt(15.5)
                }
            }

            // The big hole, and the adapter in it.
            Rectangle {
                anchors.centerIn: parent
                width: look.at(94)
                height: width
                radius: width / 2
                color: "#16171a"
                antialiasing: true
            }
            Repeater {
                model: 3

                Shape {
                    id: arm

                    required property int index

                    anchors.centerIn: parent
                    width: look.at(110)
                    height: width
                    rotation: 20 + index * 120
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        strokeWidth: 9.5 * look.u
                        strokeColor: "#f6c531"
                        fillColor: "transparent"
                        capStyle: ShapePath.RoundCap
                        startX: arm.width / 2
                        startY: arm.height / 2
                        PathCubic {
                            control1X: arm.width / 2 + 12 * look.u
                            control1Y: arm.height / 2 - 14 * look.u
                            control2X: arm.width / 2 + 8 * look.u
                            control2Y: arm.height / 2 - 30 * look.u
                            x: arm.width / 2 - 10 * look.u
                            y: arm.height / 2 - 42 * look.u
                        }
                    }
                }
            }
            Rectangle {
                anchors.centerIn: parent
                width: look.at(91)
                height: width
                radius: width / 2
                color: "transparent"
                border.width: look.px(8)
                border.color: "#f6c531"
                antialiasing: true
            }
            Rectangle {
                anchors.centerIn: parent
                width: look.at(76)
                height: width
                radius: width / 2
                color: "transparent"
                border.width: look.px(0.8)
                border.color: "#d9a41d"
                antialiasing: true
            }
            Rectangle {
                anchors.centerIn: parent
                width: look.at(30)
                height: width
                radius: width / 2
                color: "#f6c531"
                antialiasing: true

                Rectangle {
                    anchors.centerIn: parent
                    width: look.at(20)
                    height: width
                    radius: width / 2
                    color: "transparent"
                    border.width: look.px(1.2)
                    border.color: "#d9a41d"
                    antialiasing: true
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: look.at(10.8)
                    height: width
                    radius: width / 2
                    color: "#0d0e10"
                    antialiasing: true
                }
            }
        }
    }

    // --- the sleeve ------------------------------------------------------------

    Item {
        id: sleeve

        width: look.at(520)
        height: width

        CardEdge {
            anchors.fill: parent
            radius: look.at(3)
            outside: true
            blur: 22 * look.u
            down: 12 * look.u
            tone: Qt.rgba(0.02, 0.05, 0.12, 0.8 * look.shaded)
        }
        CardCover {
            anchors.fill: parent
            art: look.art
            colour: look.base
        }
        // Enough shade in the corner for what is set there, on any cover.
        Rectangle {
            width: parent.width
            height: look.at(150)
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.38) }
                GradientStop { position: 0.55; color: Qt.rgba(0, 0, 0, 0.2) }
                GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0) }
            }
        }
        Rectangle {
            y: parent.height - height
            width: parent.width
            height: look.at(80)
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0) }
                GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.3) }
            }
        }
        // The record inside, pressing through the paper; the light across it;
        // and the opening's shade.
        CardSheen {
            anchors.fill: parent
            outwards: true
            middle: Qt.point(0.53, 0.5)
            stops: Qt.vector4d(0.9, 0.925, 0.96, 0.99)
            c0: Qt.rgba(1, 1, 1, 0)
            c1: Qt.rgba(1, 1, 1, 0.16)
            c2: Qt.rgba(0, 0, 0, 0.08)
            c3: Qt.rgba(0, 0, 0, 0)
            reach: Qt.size(0.49, 0.49)
        }
        CardSheen {
            anchors.fill: parent
            degrees: 118
            stops: Qt.vector4d(0, 0.34, 0.4, 1)
            c0: Qt.rgba(1, 1, 1, 0.16)
            c1: Qt.rgba(1, 1, 1, 0)
        }
        CardSheen {
            anchors.fill: parent
            degrees: 90
            stops: Qt.vector4d(0.95, 1, 1, 1)
            c0: Qt.rgba(0, 0, 0, 0)
            c1: Qt.rgba(0, 0, 0, 0.26)
        }
        Rectangle {
            width: parent.width
            height: look.px(1)
            color: Qt.rgba(1, 1, 1, 0.4)
        }
        Rectangle {
            width: look.px(1)
            height: parent.height
            color: Qt.rgba(1, 1, 1, 0.22)
        }
        Rectangle {
            y: parent.height - height
            width: parent.width
            height: look.px(1.5)
            color: Qt.rgba(0, 0, 0, 0.35)
        }

        CardType {
            u: look.u
            x: look.at(26)
            width: look.at(468)
            down: 18
            tall: 42
            size: 33
            text: look.artist !== "" ? look.artist : look.title
            color: "white"
            font.family: "Oswald"
            font.weight: Font.DemiBold
        }
        CardType {
            u: look.u
            x: look.at(26)
            width: look.at(468)
            down: 59
            tall: 32
            size: 24
            text: look.artist !== "" ? look.title : ""
            color: Qt.rgba(1, 1, 1, 0.92)
            font.family: "Oswald"
        }
        CardType {
            u: look.u
            x: look.at(26)
            width: look.at(200)
            down: 474
            tall: 30
            size: 21
            spaced: 0.04
            text: "45 RPM"
            color: "#ffe3bd"
            font.family: "Oswald"
            font.weight: Font.DemiBold
        }
    }
}
