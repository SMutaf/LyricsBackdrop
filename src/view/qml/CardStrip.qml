import QtQuick
import QtQuick.Effects

// A strip from a photo booth, lying a little crooked: three pictures of the
// cover one over another -- as it is, in black and white, and closer in and
// faded brown with the day printed in its corner -- and the line written by
// hand on the white under them.
CardPlate {
    id: look

    look: "strip"
    telling: true

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 101
        base: "#faf9f5"
        clouds: 2
        grain: 2.5
    }

    component Frame: Item {
        id: frame

        property real down: 0

        x: look.at(24)
        y: look.at(frame.down)
        width: look.at(382)
        height: look.at(206)
        clip: true
    }
    // The paper's edge round a picture, and the lens's shade in its corners.
    component Shade: Item {
        anchors.fill: parent

        CardEdge {
            anchors.fill: parent
            blur: 34 * look.u
            tone: Qt.rgba(0.04, 0, 0.08, 0.27)
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: 1
            border.color: Qt.rgba(0, 0, 0, 0.22)
        }
    }

    Frame {
        down: 24

        CardCover {
            y: look.at(-40)
            width: parent.width
            height: width
            detail: look.fine
            art: look.art
            colour: look.base
        }
        Shade {}
    }
    Frame {
        down: 242

        CardPrint {
            anchors.fill: parent
            art: look.art
            colour: look.base
            unit: look.u
            fine: look.fine
            cropX: 0.22
            cropY: 0.16
            cropWide: 0.62
            hard: 1.3
            middle: 0.5
            grain: 14
            ink: "#161619"
            paper: "#faf9f6"
        }
        Shade {}
    }
    Frame {
        down: 460

        CardCover {
            id: faded

            x: look.at(-150)
            y: look.at(-250)
            width: look.at(720)
            height: width
            visible: false
            detail: look.fine
            art: look.art
            colour: look.base
        }
        MultiEffect {
            anchors.fill: faded
            source: faded
            autoPaddingEnabled: false
            saturation: -0.3
            brightness: 0.12
            contrast: -0.08
            colorization: 0.45
            colorizationColor: "#ffd9a0"
        }
        Shade {}

        Text {
            id: stamp

            x: parent.width - width - look.at(14)
            y: parent.height - height - look.at(5)
            text: Qt.formatDate(look.now, "dd MM ''yy")
            color: "#ff9a3c"
            font.family: "Space Mono"
            font.weight: Font.Bold
            font.pixelSize: look.pt(21)
            font.letterSpacing: 0.02 * look.pt(21)
        }
        MultiEffect {
            anchors.fill: stamp
            source: stamp
            blurEnabled: true
            blur: 1
            blurMax: Math.max(4, Math.min(32, Math.round(9 * look.u)))
            brightness: 0.1
            opacity: 0.9
        }
    }

    // The gloss, right down the strip.
    CardSheen {
        anchors.fill: parent
        degrees: 104
        stops: Qt.vector4d(0.3, 0.38, 0.47, 0.48)
        c0: Qt.rgba(1, 1, 1, 0)
        c1: Qt.rgba(1, 1, 1, 0.2)
        c2: Qt.rgba(1, 1, 1, 0.07)
        c3: Qt.rgba(1, 1, 1, 0)
    }
}
