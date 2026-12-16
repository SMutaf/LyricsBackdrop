import QtQuick
import QtQuick.Shapes

// Capsule: the long pill a tiled desktop keeps its music in, the way people
// who set up their own bars and panels draw it -- flat, quiet and dark, in
// one colour taken from the cover. The cover a round disc at one end that
// turns while the song plays, the song's progress a ring round it, the name
// and the singer small over the line being sung, and a few bars at the
// other end that move with the sound.
//
// Drawn on a pill of 1200 by 260 units; everything below is in those. The
// type is the system's own, so the pill reads as part of whichever desktop
// it is on.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1200

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"
    readonly property bool grey: look.base.hslSaturation < 0.08

    // The pill: the cover's hue, deep enough that pale words read on it
    // whatever colour is chosen.
    readonly property color body: Qt.hsla(look.grey ? 0.62 : look.base.hslHue,
                                          look.grey ? 0.12 : Math.min(0.42, look.base.hslSaturation * 0.6),
                                          0.12, 1)
    // The one colour it is lit in: the same hue, light and clear.
    readonly property color accent: Qt.hsla(look.grey ? 0.62 : look.base.hslHue,
                                            look.grey ? 0.25 : Math.max(0.55, look.base.hslSaturation),
                                            0.7, 1)
    readonly property color text: "#eef0f4"
    readonly property color dim: Qt.rgba(0.93, 0.94, 0.96, 0.55)

    function px(n) {
        return Math.max(1, n * look.u);
    }

    CardLevel {
        id: level
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
    }

    // The disc's turn, a slow one: a record's speed would only blur it.
    property real turn: 0
    FrameAnimation {
        running: look.playing
        onTriggered: look.turn = (look.turn + Math.min(0.1, Math.max(0, frameTime)) * 18) % 360
    }

    // --- the pill --------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        color: look.body
    }

    // Its edge, lit a little along the top as a panel's is.
    Rectangle {
        anchors.fill: parent
        radius: look.h / 2
        color: "transparent"
        border.width: look.px(2)
        border.color: Qt.rgba(1, 1, 1, 0.07)
    }
    Rectangle {
        x: look.h * 0.5
        y: look.px(2)
        width: look.w - look.h
        height: look.px(2)
        color: Qt.rgba(1, 1, 1, 0.06)
    }

    // --- the disc and the ring -------------------------------------------------

    Item {
        id: disc

        readonly property real side: look.px(196)

        x: look.px(32)
        y: (look.h - disc.side) / 2
        width: disc.side
        height: disc.side

        // The ring: the whole of it faint, as far as the song has gone lit.
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: Qt.rgba(1, 1, 1, 0.1)
                strokeWidth: look.px(7)
                fillColor: "transparent"
                PathAngleArc {
                    centerX: disc.side / 2; centerY: disc.side / 2
                    radiusX: disc.side / 2 - look.px(4); radiusY: radiusX
                    startAngle: 0; sweepAngle: 360
                }
            }
            ShapePath {
                strokeColor: look.accent
                strokeWidth: look.px(7)
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: disc.side / 2; centerY: disc.side / 2
                    radiusX: disc.side / 2 - look.px(4); radiusY: radiusX
                    startAngle: -90
                    sweepAngle: 360 * Math.max(0.001, Math.min(1, look.card !== null ? look.card.progress : 0))
                }
            }
        }

        CardCover {
            anchors.centerIn: parent
            width: disc.side - look.px(30)
            height: width
            radius: width / 2
            rotation: look.turn

            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }

        // A spindle hole, so that it reads as a disc that turns.
        Rectangle {
            anchors.centerIn: parent
            width: look.px(20)
            height: width
            radius: width / 2
            color: look.body
            border.width: look.px(2)
            border.color: Qt.rgba(1, 1, 1, 0.18)
        }
    }

    // --- the name --------------------------------------------------------------

    Row {
        x: look.px(268)
        y: look.px(64)
        width: look.w - x - look.px(230)
        spacing: look.px(14)

        Text {
            id: name
            width: Math.min(implicitWidth, parent.width * 0.62)
            text: look.card !== null ? look.card.title : ""
            color: look.accent
            elide: Text.ElideRight
            font.pixelSize: Math.round(look.px(34))
            font.weight: Font.DemiBold
        }
        Text {
            text: "·"
            color: look.dim
            visible: name.text !== "" && singer.text !== ""
            font.pixelSize: Math.round(look.px(34))
        }
        Text {
            id: singer
            width: parent.width - name.width - look.px(50)
            text: look.card !== null ? look.card.artist : ""
            color: look.dim
            elide: Text.ElideRight
            font.pixelSize: Math.round(look.px(34))
        }
    }

    // --- the bars --------------------------------------------------------------

    Row {
        anchors.right: parent.right
        anchors.rightMargin: look.px(84)
        y: (look.h - look.px(96)) / 2
        height: look.px(96)
        spacing: look.px(9)

        Repeater {
            // Low to high, as a spectrum reads: the low end taller, and each
            // bar following its own part of the sound where there is one.
            model: [0.7, 1.0, 0.85, 0.6, 0.75, 0.5, 0.35]

            Item {
                id: slot

                required property real modelData
                required property int index

                readonly property var rhythm: look.card !== null ? look.card.rhythm : null
                readonly property real band: !look.playing || slot.rhythm === null || !slot.rhythm.active ? 0
                                             : Number(slot.index < 2 ? slot.rhythm.bass
                                                      : slot.index < 5 ? slot.rhythm.mid
                                                      : slot.rhythm.treble) || 0
                readonly property real lift: Math.min(1, 0.12 + Math.max(level.value, slot.band) * slot.modelData)

                width: look.px(12)
                height: look.px(96)

                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width
                    height: Math.max(parent.width, parent.height * slot.lift)
                    radius: width / 2
                    color: look.accent
                    opacity: 0.9
                }
            }
        }
    }
}
