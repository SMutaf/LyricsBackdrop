import QtQuick

// Tape, as a modern deck's window: a dark glass panel with the cover's
// colours glowing through it, blurred past recognition; across its top a
// wide window where the two reels turn while it plays, the tape passing from
// one pack to the other as the song goes on; and under it the song, the
// singer, a counter and the words, in one clean sans, with a thin line for
// how far the song has got.
//
// One of three ways to draw the tape card, chosen in its settings: this
// deck, a clear cassette (CardTapeClear) and a pocket player
// (CardTapePocket).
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
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    // The packs: the tape leaves the left one for the right as the song
    // goes on. In units, their radii.
    readonly property real hubR: 50
    readonly property real leftR: look.hubR + 10 + 50 * (1 - look.progress)
    readonly property real rightR: look.hubR + 10 + 50 * look.progress

    // The tape passes the heads at one speed, so the reel with less on it
    // turns faster: degrees a second, the speed over the pack's radius.
    property real turnLeft: 0
    property real turnRight: 0

    FrameAnimation {
        running: look.playing
        onTriggered: {
            const dt = Math.min(0.1, Math.max(0, frameTime));
            look.turnLeft = (look.turnLeft + dt * 5200 / look.leftR) % 360;
            look.turnRight = (look.turnRight + dt * 5200 / look.rightR) % 360;
        }
    }

    // --- the panel -------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        color: "#101214"
    }

    // The cover's colours behind the glass: the cover read at a handful of
    // pixels and drawn large, smoothed, so only its colours are left.
    Item {
        anchors.fill: parent
        clip: true

        CardCover {
            readonly property real side: 10

            x: -look.w * 0.1
            y: -look.h * 0.25
            width: side
            height: side
            scale: look.w * 1.2 / side
            transformOrigin: Item.TopLeft
            smooth: true
            // A colour of the user's own takes the cover's place here.
            art: look.card !== null && look.card.colourMode !== "custom" ? look.card.artwork : ""
            colour: look.base
            opacity: 0.75
        }
    }

    // A darker foot, so the words read on any cover.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0.04, 0.045, 0.05, 0.05) }
            GradientStop { position: 0.55; color: Qt.rgba(0.04, 0.045, 0.05, 0.4) }
            GradientStop { position: 1.0; color: Qt.rgba(0.04, 0.045, 0.05, 0.7) }
        }
    }

    // --- the window ------------------------------------------------------------

    Rectangle {
        id: window

        x: look.px(56)
        y: look.px(50)
        width: look.w - look.px(112)
        height: look.px(250)
        radius: height / 2
        color: Qt.rgba(0, 0, 0, 0.45)
        border.width: Math.max(1, look.px(1.5))
        border.color: Qt.rgba(1, 1, 1, 0.12)
        clip: true

        // The tape between the packs, along their undersides.
        Rectangle {
            x: look.px(140)
            y: look.px(125 + look.leftR) - height / 2
            width: look.px(window.width / look.u - 280)
            height: look.px(4)
            color: "#3c281e"
            rotation: Math.atan2((look.rightR - look.leftR), (window.width / look.u - 280)) * 180 / Math.PI
            transformOrigin: Item.Left
            antialiasing: true
        }

        CardReel {
            x: look.px(140) - width / 2
            y: look.px(125) - height / 2
            hub: look.px(look.hubR * 2)
            pack: look.px(look.leftR * 2)
            turn: look.turnLeft
            tape: Qt.rgba(0.36, 0.25, 0.19, 0.95)
        }
        CardReel {
            x: window.width - look.px(140) - width / 2
            y: look.px(125) - height / 2
            hub: look.px(look.hubR * 2)
            pack: look.px(look.rightR * 2)
            turn: look.turnRight
            tape: Qt.rgba(0.36, 0.25, 0.19, 0.95)
        }

        // The glass over it: a sheen from the top.
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.1) }
                GradientStop { position: 0.45; color: Qt.rgba(1, 1, 1, 0.0) }
            }
        }
    }

    // --- the song --------------------------------------------------------------

    Text {
        x: look.px(60)
        y: look.px(326)
        width: look.w - look.px(260)
        text: look.card !== null ? look.card.title : ""
        color: "#ffffff"
        elide: Text.ElideRight
        font.family: "Segoe UI Variable Display"
        font.weight: Font.DemiBold
        font.pixelSize: look.px(40)
    }
    Text {
        x: look.px(60)
        y: look.px(378)
        width: look.w - look.px(260)
        text: look.card !== null ? look.card.artist : ""
        color: "#ffffff"
        opacity: 0.6
        elide: Text.ElideRight
        font.family: "Segoe UI Variable Display"
        font.pixelSize: look.px(26)
    }
    // The counter: which line it is on.
    Text {
        anchors.right: parent.right
        anchors.rightMargin: look.px(60)
        y: look.px(334)
        text: {
            const n = look.card !== null ? Math.max(0, look.card.lineNumber) : 0;
            return ("000" + n).slice(-4);
        }
        color: "#ffffff"
        opacity: 0.7
        font.family: "Space Mono"
        font.pixelSize: look.px(26)
        font.letterSpacing: look.px(2)
    }

    // How far the song has got.
    Rectangle {
        x: look.px(60)
        y: look.h - look.px(44)
        width: look.w - look.px(120)
        height: look.px(5)
        radius: height / 2
        color: Qt.rgba(1, 1, 1, 0.15)

        Rectangle {
            width: Math.round(parent.width * look.progress)
            height: parent.height
            radius: height / 2
            color: "#ffffff"
        }
    }
}
