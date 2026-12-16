import QtQuick

// Swiss poster: the grid and the plain sans of the concert posters of the
// fifties and sixties. A circle in the cover's colour and a black square
// laid over it, the band and the song small in the corner, the time in the
// other, and the line being sung set large and heavy across the foot.
//
// Drawn on a poster of 600 by 820 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 600

    readonly property color base: look.card !== null ? look.card.base : "#e2402b"
    readonly property color disc: look.base.hslSaturation < 0.1 ? "#e2402b"
                                  : Qt.hsla(look.base.hslHue, Math.max(0.65, look.base.hslSaturation),
                                            Math.max(0.45, Math.min(0.56, look.base.hslLightness)), 1)

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    Rectangle {
        anchors.fill: parent
        color: "#ece8df"
    }

    // The circle turns a little while the song plays, as if the poster were
    // being looked at from a walk past it.
    property real drift: 0
    FrameAnimation {
        running: look.card !== null && look.card.spinning
        onTriggered: look.drift = (look.drift + Math.min(0.1, Math.max(0, frameTime)) * 0.25) % (Math.PI * 2)
    }

    Rectangle {
        x: -look.px(70) + Math.sin(look.drift) * look.px(10)
        y: look.px(110)
        width: look.px(470)
        height: width
        radius: width / 2
        color: look.disc
    }

    // The square, printed over the circle: where they cross it is darker
    // still.
    Rectangle {
        x: look.px(250)
        y: look.px(250)
        width: look.px(270)
        height: width
        color: "#111111"
        opacity: 0.94
    }

    // The cover, small, as the poster's one photograph.
    CardCover {
        x: look.px(422)
        y: look.px(100)
        width: look.px(140)
        height: width
        art: look.card !== null ? look.card.artwork : ""
        colour: look.base
    }

    Column {
        x: look.px(36)
        y: look.px(30)
        width: look.px(360)

        Text {
            width: parent.width
            text: look.card !== null ? look.card.artist.toLocaleLowerCase() : ""
            color: "#111111"
            elide: Text.ElideRight
            font.weight: Font.Black
            font.pixelSize: Math.round(look.px(26))
        }
        Text {
            width: parent.width
            text: look.card !== null ? look.card.title.toLocaleLowerCase() : ""
            color: "#111111"
            elide: Text.ElideRight
            font.pixelSize: Math.round(look.px(26))
        }
    }

    Text {
        x: look.w - look.px(36) - width
        y: look.px(30)
        horizontalAlignment: Text.AlignRight
        text: Qt.formatDate(new Date(), "dd.MM") + "\n" + Qt.formatTime(new Date(), "HH:mm")
        color: "#111111"
        font.pixelSize: Math.round(look.px(22))
    }
}
