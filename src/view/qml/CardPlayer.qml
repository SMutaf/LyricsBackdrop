import QtQuick
import QtQuick.Shapes

// Player: a pocket player, compact and calm. A screen's worth of glass on
// graphite in one clear sans: a status bar with its play mark and level
// bars, the cover and the song beside it, the words, and under the glass
// the wheel turned into a ring of the song's progress round the line being
// sung -- a dial to read, not a button. One accent, from the album.
//
// Drawn on a plate of 600 by 620 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 600

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.3
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"
    readonly property int line: look.card !== null ? look.card.lineNumber : 0
    readonly property int lines: look.card !== null ? look.card.lineCount : 0

    readonly property color ink: "#f4f5f7"
    readonly property color dim: "#8b9099"
    readonly property color glass: "#0e1013"
    readonly property string face: "Segoe UI Variable Display"

    // The accent, bright enough to read on the dark glass.
    readonly property color accent: {
        const grey = look.base.hslSaturation < 0.08;
        return Qt.hsla(grey ? 0.58 : look.base.hslHue,
                       grey ? 0.15 : Math.max(0.45, Math.min(0.8, look.base.hslSaturation)),
                       Math.max(0.58, Math.min(0.7, look.base.hslLightness)), 1);
    }

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    // The status bar's four bars, each its own part of the spectrum, from
    // the bass up: up at once, down slowly, as a player's meter does.
    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 4
    }

    // --- the body --------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#2a2d33" }
            GradientStop { position: 1.0; color: "#17191d" }
        }
    }
    // The edge where the light catches it.
    Rectangle {
        x: look.px(40)
        width: look.w - look.px(80)
        height: 1
        y: 1
        color: Qt.rgba(1, 1, 1, 0.22)
    }

    // --- the screen ------------------------------------------------------------

    Rectangle {
        id: screen

        x: look.px(26)
        y: look.px(26)
        width: look.w - look.px(52)
        height: look.px(430)
        radius: look.px(18)
        color: look.glass
        border.color: Qt.rgba(0, 0, 0, 0.6)
        border.width: look.px(2)

        // Status bar.
        Text {
            x: look.px(26)
            y: look.px(19)
            text: "▶"
            color: look.accent
            font.pixelSize: look.px(13)
        }
        Text {
            x: look.px(46)
            y: look.px(16)
            text: "Now Playing"
            color: look.dim
            font.family: look.face
            font.pixelSize: look.px(15)
            font.weight: Font.DemiBold
        }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: look.px(26)
            y: look.px(18)
            spacing: look.px(3)

            Repeater {
                model: 4
                Rectangle {
                    required property int index
                    readonly property real full: look.px(16)
                    width: look.px(4)
                    height: Math.max(look.px(3), Math.round(full * Math.min(1, 0.12 + 0.88 * bands.at(index))))
                    y: full - height
                    radius: 1
                    color: look.accent
                    opacity: 0.85
                }
            }
        }
        Rectangle {
            x: look.px(26)
            y: look.px(50)
            width: screen.width - look.px(52)
            height: 1
            color: Qt.rgba(1, 1, 1, 0.07)
        }

        // The cover, its corners rounded by a ring of the glass' colour.
        Item {
            id: art

            readonly property real r: look.px(10)

            x: look.px(26)
            y: look.px(64)
            width: look.px(74)
            height: width
            clip: true

            Rectangle {
                anchors.fill: parent
                color: Qt.darker(look.base, 1.6)
            }
            Image {
                anchors.fill: parent
                source: look.card !== null ? look.card.artwork : ""
                fillMode: Image.PreserveAspectCrop
                // Decoded at the size it is drawn at, as CardCover does.
                sourceSize: Qt.size(Math.max(1, Math.round(width * Screen.devicePixelRatio)),
                                    Math.max(1, Math.round(height * Screen.devicePixelRatio)))
                asynchronous: true
                smooth: true
            }
            Rectangle {
                x: -art.r
                y: -art.r
                width: art.width + art.r * 2
                height: art.height + art.r * 2
                radius: art.r * 2
                color: "transparent"
                border.width: art.r
                border.color: look.glass
            }
        }

        Text {
            x: look.px(118)
            y: look.px(68)
            width: screen.width - x - look.px(26)
            text: look.card !== null ? look.card.title : ""
            elide: Text.ElideRight
            color: look.ink
            font.family: look.face
            font.pixelSize: look.px(22)
            font.weight: Font.DemiBold
        }
        Text {
            x: look.px(118)
            y: look.px(100)
            width: screen.width - x - look.px(26)
            text: look.card !== null ? look.card.artist : ""
            elide: Text.ElideRight
            color: look.dim
            font.family: look.face
            font.pixelSize: look.px(17)
        }
    }

    // --- the ring --------------------------------------------------------------

    Item {
        id: ring

        width: look.px(128)
        height: width
        anchors.horizontalCenter: parent.horizontalCenter
        y: look.px(474)

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: Qt.rgba(1, 1, 1, 0.08)
                strokeWidth: look.px(8)
                fillColor: "transparent"
                PathAngleArc {
                    centerX: ring.width / 2
                    centerY: ring.height / 2
                    radiusX: ring.width / 2 - look.px(8)
                    radiusY: radiusX
                    startAngle: 0
                    sweepAngle: 360
                }
            }
            ShapePath {
                strokeColor: look.accent
                strokeWidth: look.px(8)
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                PathAngleArc {
                    centerX: ring.width / 2
                    centerY: ring.height / 2
                    radiusX: ring.width / 2 - look.px(8)
                    radiusY: radiusX
                    startAngle: -90
                    sweepAngle: Math.max(0.5, 360 * look.progress)
                }
            }
        }

        // The line being sung, in the middle.
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: -look.px(5)
            text: look.line > 0 ? String(look.line) : "–"
            color: look.ink
            font.family: look.face
            font.pixelSize: look.px(30)
            font.weight: Font.DemiBold
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: look.px(22)
            text: look.lines > 0 ? "of " + look.lines : ""
            color: look.dim
            font.family: look.face
            font.pixelSize: look.px(12)
        }
    }

    // How far, either side of it.
    Column {
        anchors.right: ring.left
        anchors.rightMargin: look.px(44)
        anchors.verticalCenter: ring.verticalCenter
        spacing: look.px(2)

        Text {
            anchors.right: parent.right
            text: Math.round(look.progress * 100) + "%"
            color: look.ink
            font.family: look.face
            font.pixelSize: look.px(18)
            font.weight: Font.DemiBold
        }
        Text {
            anchors.right: parent.right
            text: "PLAYED"
            color: look.dim
            font.family: look.face
            font.pixelSize: look.px(11)
            font.letterSpacing: look.px(2)
        }
    }
    Column {
        anchors.left: ring.right
        anchors.leftMargin: look.px(44)
        anchors.verticalCenter: ring.verticalCenter
        spacing: look.px(2)

        Text {
            text: look.lines > 0 ? String(Math.max(0, look.lines - look.line)) : "–"
            color: look.ink
            font.family: look.face
            font.pixelSize: look.px(18)
            font.weight: Font.DemiBold
        }
        Text {
            text: "LINES LEFT"
            color: look.dim
            font.family: look.face
            font.pixelSize: look.px(11)
            font.letterSpacing: look.px(2)
        }
    }
}
