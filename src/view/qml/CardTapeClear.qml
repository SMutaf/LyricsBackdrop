import QtQuick

// Tape, as a clear cassette: a shell of smoked plastic with a screw in each
// corner, and on it a paper label with a band in the cover's colour, the
// song written across it by hand, the cover stuck on in a corner and the
// words under it. Through the window cut in the label the two reels turn
// while it plays, the tape passing from one pack to the other as the song
// goes on; along the foot, the shell's lighter ridge where the heads go in.
//
// Drawn on a plate of 1040 by 660 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1040

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.35
    readonly property color base: look.card !== null ? look.card.base : "#d9654b"

    // The band, in the album's colour, kept to a printer's ink: never so
    // dark or so pale that the letters on it are lost.
    readonly property color band: {
        const grey = look.base.hslSaturation < 0.08;
        return Qt.hsla(grey ? 0.03 : look.base.hslHue,
                       grey ? 0.45 : Math.max(0.45, Math.min(0.75, look.base.hslSaturation)),
                       Math.max(0.45, Math.min(0.58, look.base.hslLightness)), 1);
    }

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    readonly property real hubR: 46
    readonly property real leftR: look.hubR + 8 + 30 * (1 - look.progress)
    readonly property real rightR: look.hubR + 8 + 30 * look.progress

    property real turnLeft: 0
    property real turnRight: 0

    FrameAnimation {
        running: look.playing
        onTriggered: {
            const dt = Math.min(0.1, Math.max(0, frameTime));
            look.turnLeft = (look.turnLeft + dt * 3600 / look.leftR) % 360;
            look.turnRight = (look.turnRight + dt * 3600 / look.rightR) % 360;
        }
    }

    // --- the shell ------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#6d7a86" }
            GradientStop { position: 0.45; color: "#4a5660" }
            GradientStop { position: 1.0; color: "#3a444d" }
        }
    }
    // Light caught along its top edge.
    Rectangle {
        width: look.w
        height: look.px(3)
        color: Qt.rgba(1, 1, 1, 0.45)
    }

    Repeater {
        model: [Qt.point(0, 0), Qt.point(1, 0), Qt.point(0, 1), Qt.point(1, 1)]

        Rectangle {
            required property point modelData

            x: modelData.x === 0 ? look.px(20) : look.w - look.px(44)
            y: modelData.y === 0 ? look.px(20) : look.h - look.px(44)
            width: look.px(24)
            height: width
            radius: width / 2
            border.width: Math.max(1, look.px(2))
            border.color: "#55595d"
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#e6e6e6" }
                GradientStop { position: 1.0; color: "#8e9296" }
            }

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.7
                height: Math.max(1, look.px(2.5))
                rotation: 35
                color: "#55595d"
            }
        }
    }

    // The ridge along the foot.
    Item {
        x: look.px(160)
        y: look.h - look.px(140)
        width: look.w - look.px(320)
        height: look.px(140)

        Rectangle {
            anchors.fill: parent
            anchors.leftMargin: look.px(30)
            anchors.rightMargin: look.px(30)
            color: Qt.rgba(1, 1, 1, 0.1)
            border.width: Math.max(1, look.px(1.5))
            border.color: Qt.rgba(1, 1, 1, 0.22)
        }
    }

    // --- the label -------------------------------------------------------------

    Rectangle {
        id: label

        x: look.px(56)
        y: look.px(44)
        width: look.w - look.px(112)
        height: look.px(420)
        radius: look.px(16)
        color: "#f4efe4"
        clip: true

        Rectangle {
            width: parent.width
            height: look.px(60)
            color: look.band

            Text {
                x: look.px(28)
                anchors.verticalCenter: parent.verticalCenter
                text: "SIDE A"
                color: "#ffffff"
                font.family: "Space Mono"
                font.bold: true
                font.pixelSize: look.px(24)
                font.letterSpacing: look.px(6)
            }
            Text {
                anchors.right: parent.right
                anchors.rightMargin: look.px(28)
                anchors.verticalCenter: parent.verticalCenter
                text: "C-60"
                color: "#ffffff"
                font.family: "Space Mono"
                font.bold: true
                font.pixelSize: look.px(24)
                font.letterSpacing: look.px(6)
            }
        }

        // The song, written on by hand.
        Text {
            x: look.px(32)
            y: look.px(70)
            width: parent.width - look.px(200)
            text: look.card !== null
                  ? look.card.title + (look.card.artist !== "" ? "  —  " + look.card.artist : "")
                  : ""
            color: "#2a2a2a"
            elide: Text.ElideRight
            font.family: "Caveat Brush"
            font.pixelSize: look.px(50)
        }

        // The cover, stuck on.
        Rectangle {
            x: parent.width - look.px(150)
            y: look.px(80)
            width: look.px(124)
            height: width
            rotation: 3
            antialiasing: true
            color: "#ffffff"

            CardCover {
                anchors.fill: parent
                anchors.margins: look.px(5)
                detail: 2
                art: look.card !== null ? look.card.artwork : ""
                colour: look.base
            }
        }

        // The window cut in the label, and the reels through it.
        Rectangle {
            id: window

            x: look.px(220) - label.x
            y: look.px(318) - label.y
            width: look.w - look.px(440)
            height: look.px(136)
            radius: height / 2
            color: "#20272d"
            clip: true

            Rectangle {
                x: look.px(68)
                y: look.px(68 + look.leftR) - height / 2
                width: window.width - look.px(136)
                height: look.px(3)
                color: "#3a2a22"
            }
            CardReel {
                x: look.px(68) - width / 2
                y: look.px(68) - height / 2
                hub: look.px(look.hubR * 2)
                pack: look.px(look.leftR * 2)
                turn: look.turnLeft
                tape: "#3a2a22"
            }
            CardReel {
                x: window.width - look.px(68) - width / 2
                y: look.px(68) - height / 2
                hub: look.px(look.hubR * 2)
                pack: look.px(look.rightR * 2)
                turn: look.turnRight
                tape: "#3a2a22"
            }
            Rectangle {
                anchors.fill: parent
                radius: parent.radius
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.16) }
                    GradientStop { position: 0.5; color: Qt.rgba(1, 1, 1, 0.0) }
                }
            }
        }
    }
}
