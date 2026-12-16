import QtQuick

// Festival poster: a summer weekend's line-up, the band playing now set
// largest at the top, the rest of the bill under it in smaller and smaller
// type, a sun rising behind it all -- the cover, cut round -- and the line
// being sung across the dark ground at its foot.
//
// The other names on the bill are made up and always the same.
//
// Drawn on a poster of 600 by 820 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 600

    readonly property color base: look.card !== null ? look.card.base : "#e8573a"
    readonly property color ink: "#2b2140"
    readonly property color paper: "#f2e3c6"
    // The bill's second colour: the cover's, kept to a printer's warm ink.
    readonly property color hot: look.base.hslSaturation < 0.1 ? "#e8573a"
                                 : Qt.hsla(look.base.hslHue, Math.max(0.6, look.base.hslSaturation), 0.52, 1)

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    Rectangle {
        anchors.fill: parent
        color: look.paper
    }

    // The sun: the cover, round, half risen over the ground, with a ring
    // of the bill's colour round it.
    Item {
        clip: true
        width: look.w
        height: look.px(690)

        Rectangle {
            x: (look.w - width) / 2
            y: look.px(560)
            width: look.px(380)
            height: width
            radius: width / 2
            color: look.hot
        }
        CardCover {
            x: Math.round((look.w - width) / 2)
            y: look.px(580)
            width: look.px(340)
            height: width
            radius: width / 2
            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }
    }

    // The ground.
    Rectangle {
        y: look.px(690)
        width: look.w
        height: look.h - y
        color: look.ink
    }

    Text {
        y: look.px(40)
        width: look.w
        horizontalAlignment: Text.AlignHCenter
        text: "FRI  ·  SAT  ·  SUN"
        color: look.ink
        font.family: "Space Mono"
        font.pixelSize: Math.round(look.px(22))
        font.letterSpacing: look.px(5)
    }

    // The headliner: as large as its name lets it be, on up to three lines.
    Text {
        x: look.px(30)
        y: look.px(84)
        width: look.w - look.px(60)
        height: look.px(270)

        text: look.card !== null && look.card.artist !== "" ? look.card.artist.toLocaleUpperCase() : "TONIGHT"
        color: look.ink
        wrapMode: Text.WordWrap
        maximumLineCount: 3
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.round(look.px(30))
        lineHeight: 0.92
        font.family: "Bungee"
        font.pixelSize: Math.round(look.px(96))
    }

    Column {
        y: look.px(372)
        width: look.w
        spacing: look.px(6)

        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "NIGHT STATIC  ·  VELVET HOURS"
            color: look.hot
            font.family: "Oswald"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.px(36))
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "PAPER MOONS  ·  LOW TIDE  ·  ORBITAL"
            color: look.ink
            font.family: "Oswald"
            font.pixelSize: Math.round(look.px(27))
        }
        Text {
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "STATIC BLOOM  ·  NOBODY ELSE  ·  THE LATE HOURS"
            color: look.ink
            opacity: 0.7
            font.family: "Oswald"
            font.pixelSize: Math.round(look.px(21))
        }
    }

    // The song, small, under the bill.
    Text {
        y: look.px(500)
        width: look.w
        horizontalAlignment: Text.AlignHCenter
        text: look.card !== null ? look.card.title.toLocaleUpperCase() : ""
        color: look.hot
        elide: Text.ElideRight
        font.family: "Oswald"
        font.weight: Font.Bold
        font.letterSpacing: look.px(3)
        font.pixelSize: Math.round(look.px(24))
    }
}
