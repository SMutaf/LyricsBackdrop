import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs

// CD: a jewel case. A hinge down the left, the cover behind the plastic, the
// disc beside it with its rainbow sheen turning while the song plays, a red
// band wrapped round the right edge, and the song's name at the foot.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("", look.width, look.height)
    readonly property real w: look.width
    readonly property real edge: Math.round(look.w * 0.035)

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#f2f3f6" }
            GradientStop { position: 1.0; color: "#dadbe0" }
        }
    }

    // The disc, half out from behind the cover.
    Item {
        id: disc

        width: look.p.cdDisc
        height: width
        x: look.p.cdLeft + look.p.cdCover - width * 0.42
        y: look.p.cdTop + (look.p.cdCover - height) / 2

        Shape {
            id: rainbow

            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: -1
                fillGradient: ConicalGradient {
                    centerX: disc.width / 2
                    centerY: disc.height / 2
                    angle: 0
                    GradientStop { position: 0.00; color: "#d7dbe2" }
                    GradientStop { position: 0.12; color: "#f4cfe3" }
                    GradientStop { position: 0.25; color: "#d3e3f7" }
                    GradientStop { position: 0.37; color: "#e3f3cf" }
                    GradientStop { position: 0.50; color: "#d7dbe2" }
                    GradientStop { position: 0.62; color: "#f6e1c6" }
                    GradientStop { position: 0.75; color: "#d6cff4" }
                    GradientStop { position: 0.87; color: "#cdeef0" }
                    GradientStop { position: 1.00; color: "#d7dbe2" }
                }

                PathAngleArc {
                    centerX: disc.width / 2
                    centerY: disc.height / 2
                    radiusX: disc.width / 2
                    radiusY: disc.height / 2
                    startAngle: 0
                    sweepAngle: 360
                }
            }

            RotationAnimation on rotation {
                running: look.card !== null && look.card.spinning
                from: 0
                to: 360
                duration: 5000
                loops: Animation.Infinite
            }
        }

        // The clear ring, the hub and the hole.
        Rectangle {
            anchors.centerIn: parent
            width: disc.width * 0.36
            height: width
            radius: width / 2
            color: Qt.rgba(0.93, 0.94, 0.96, 0.85)
            border.width: 1
            border.color: Qt.rgba(0, 0, 0, 0.08)
        }

        Rectangle {
            anchors.centerIn: parent
            width: disc.width * 0.15
            height: width
            radius: width / 2
            color: "#c9ccd3"
        }

        Rectangle {
            anchors.centerIn: parent
            width: disc.width * 0.07
            height: width
            radius: width / 2
            color: "#e6e7eb"
        }

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "transparent"
            border.width: 1
            border.color: Qt.rgba(0, 0, 0, 0.12)
        }
    }

    // The cover, with a little shadow on the disc.
    Rectangle {
        x: look.p.cdLeft + 2
        y: look.p.cdTop + 3
        width: look.p.cdCover
        height: look.p.cdCover
        color: Qt.rgba(0, 0, 0, 0.18)
    }

    CardCover {
        x: look.p.cdLeft
        y: look.p.cdTop
        width: look.p.cdCover
        height: look.p.cdCover

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#888"
    }

    // The case: its edge and the light on its plastic.
    Rectangle {
        anchors.fill: parent
        anchors.margins: look.edge
        color: "transparent"
        radius: 4
        border.width: 1
        border.color: "#b9bcc4"
    }

    Rectangle {
        x: look.edge
        y: look.edge
        width: look.w - look.edge * 2
        height: (look.height - look.edge * 2) * 0.55
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.35) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // The hinge.
    Rectangle {
        x: look.edge
        y: look.edge
        width: look.p.hinge
        height: look.height - look.edge * 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "#c4c7ce" }
            GradientStop { position: 0.5; color: "#eceef1" }
            GradientStop { position: 1.0; color: "#c8cbd2" }
        }

        Repeater {
            model: 3

            Rectangle {
                required property int index

                x: parent.width * (0.3 + index * 0.2)
                width: 1
                height: parent.height
                color: Qt.rgba(0, 0, 0, 0.1)
            }
        }
    }

    // The band round the right edge.
    Rectangle {
        id: band

        x: look.w - look.edge - width
        y: look.edge
        width: Math.round(look.w * 0.055)
        height: look.height - look.edge * 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "#a50d24" }
            GradientStop { position: 0.4; color: "#cf1430" }
            GradientStop { position: 1.0; color: "#b10f28" }
        }

        Text {
            anchors.centerIn: parent
            rotation: 90
            text: "STEREO  ·  DIGITAL"
            color: "#ffffff"
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
            font.pixelSize: Math.max(7, Math.round(look.w * 0.028))
            font.letterSpacing: (Math.max(7, Math.round(look.w * 0.028))) * 0.35
        }
    }

    // The foot: the song's name and its singer, over a rule.
    Rectangle {
        x: look.p.cdLeft
        y: look.height - look.edge - look.p.cdFoot
        width: look.w * 0.73
        height: 1
        color: "#c4c6cc"
    }

    Column {
        x: look.p.cdLeft
        y: look.height - look.edge - look.p.cdFoot + look.w * 0.03
        width: look.w * 0.73
        spacing: look.w * 0.006

        Text {
            width: parent.width
            text: look.card !== null ? look.card.title : ""
            color: "#1c1c1e"
            elide: Text.ElideRight
            font.family: "Bahnschrift"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.w * 0.042)
        }

        Text {
            width: parent.width
            text: look.card !== null ? look.card.artist : ""
            color: "#6e6e73"
            elide: Text.ElideRight
            font.family: "Bahnschrift"
            font.pixelSize: Math.round(look.w * 0.032)
        }
    }
}
