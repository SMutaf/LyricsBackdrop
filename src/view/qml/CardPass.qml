import QtQuick
import QtQuick.Shapes

// Backstage pass: the laminated card crew wear round their necks, with
// its slot punched for the lanyard. A black band that says what it lets you
// into, the cover as the photograph, the tour and the night beside it, the
// words printed under them, a foil seal that catches the light and the
// areas it opens printed along its foot.
//
// Drawn on a card of 460 by 660 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 460

    readonly property color base: look.card !== null ? look.card.base : "#c22"
    readonly property color red: look.base.hslSaturation < 0.1 ? "#c8261e"
                                 : Qt.hsla(look.base.hslHue, Math.max(0.6, look.base.hslSaturation), 0.45, 1)

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    // The card, and the sheen of its laminate.
    Rectangle {
        anchors.fill: parent
        color: "#fbfbf9"
    }
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0) }
            GradientStop { position: 0.55; color: Qt.rgba(1, 1, 1, 0) }
            GradientStop { position: 0.7; color: Qt.rgba(0.85, 0.9, 1, 0.22) }
            GradientStop { position: 0.85; color: Qt.rgba(1, 1, 1, 0) }
        }
    }

    // The slot.
    Rectangle {
        x: (look.w - width) / 2
        y: look.px(22)
        width: look.px(96)
        height: look.px(18)
        radius: height / 2
        color: "#2a2a2a"
        border.width: look.px(3)
        border.color: "#c9c9c9"
    }

    Rectangle {
        x: look.px(22)
        y: look.px(60)
        width: look.w - look.px(44)
        height: look.px(104)
        color: "#111111"

        Text {
            anchors.fill: parent
            anchors.margins: look.px(8)
            text: "ALL ACCESS"
            color: "#ffffff"
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            fontSizeMode: Text.Fit
            font.family: "Archivo Black"
            font.pixelSize: Math.round(look.px(70))
        }
    }

    // The photograph.
    Rectangle {
        x: look.px(22)
        y: look.px(184)
        width: look.px(176)
        height: width
        color: "#111111"

        CardCover {
            anchors.fill: parent
            anchors.margins: look.px(5)
            art: look.card !== null ? look.card.artwork : ""
            detail: 2
            colour: look.base
        }
    }

    Column {
        x: look.px(216)
        y: look.px(188)
        width: look.w - x - look.px(22)
        spacing: look.px(4)

        Text {
            width: parent.width
            text: look.card !== null && look.card.artist !== "" ? look.card.artist.toLocaleUpperCase() : "ON TOUR"
            color: "#111111"
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
            font.family: "Space Mono"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.px(24))
        }
        Text {
            text: "WORLD TOUR"
            color: look.red
            font.family: "Space Mono"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.px(22))
        }
        Text {
            text: "NIGHT " + Qt.formatDate(new Date(), "dd")
            color: "#111111"
            font.family: "Space Mono"
            font.pixelSize: Math.round(look.px(22))
        }
    }

    Rectangle {
        x: look.px(22)
        y: look.px(378)
        width: look.w - look.px(44)
        height: look.px(2)
        color: "#d8d8d4"
    }

    // The foil seal: a disc of rainbow, turning slowly while the song plays.
    property real sheen: 0
    FrameAnimation {
        running: look.card !== null && look.card.spinning
        onTriggered: look.sheen = (look.sheen + Math.min(0.1, Math.max(0, frameTime)) * 40) % 360
    }

    Shape {
        x: look.w - look.px(96)
        y: look.h - look.px(96)
        width: look.px(66)
        height: width
        preferredRendererType: Shape.CurveRenderer
        opacity: 0.9

        ShapePath {
            strokeColor: Qt.rgba(1, 1, 1, 0.8)
            strokeWidth: look.px(2)
            fillGradient: ConicalGradient {
                centerX: look.px(33); centerY: look.px(33)
                angle: look.sheen
                GradientStop { position: 0.0; color: "#ffd54a" }
                GradientStop { position: 0.25; color: "#7fe9ff" }
                GradientStop { position: 0.5; color: "#f7a6ff" }
                GradientStop { position: 0.75; color: "#b6ffb0" }
                GradientStop { position: 1.0; color: "#ffd54a" }
            }
            PathAngleArc {
                centerX: look.px(33); centerY: look.px(33)
                radiusX: look.px(32); radiusY: radiusX
                startAngle: 0; sweepAngle: 360
            }
        }
    }

    Text {
        x: look.px(24)
        y: look.h - look.px(58)
        text: "CREW  ·  STAGE  ·  FOH"
        color: look.red
        font.family: "Space Mono"
        font.weight: Font.Bold
        font.pixelSize: Math.round(look.px(20))
    }
}
