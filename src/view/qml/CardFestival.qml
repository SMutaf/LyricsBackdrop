import QtQuick

// Festival poster: a summer weekend's line-up, the band playing now set
// largest at the top, the rest of the bill under it in smaller and smaller
// type, the cover on it in one of four ways, and the line being sung across
// the dark ground at its foot.
//
// The four ways are faded in and out rather than hidden: drawn into the
// card's picture, a part that starts hidden can fail to be drawn when it is
// shown.
//
// The cover goes where the card's setting says: over the whole poster under
// a dark veil (the default), as a round sun with rays, as a photo stuck on,
// or as a band across the middle.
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

    readonly property string way: look.card !== null ? look.card.festivalCover : "backdrop"
    readonly property bool backdrop: look.way !== "sun" && look.way !== "photo" && look.way !== "band"

    readonly property color base: look.card !== null ? look.card.base : "#e8573a"
    readonly property color paper: "#f2e3c6"
    // On the cover the type is the paper's colour; on paper, the dark ink.
    readonly property color ink: look.backdrop ? "#f7ead0" : "#2b2140"
    readonly property color ground: "#2b2140"
    // The bill's second colour: the cover's, kept to a printer's warm ink,
    // and lighter where it is printed over the cover.
    readonly property color hot: look.base.hslSaturation < 0.1
                                 ? (look.backdrop ? "#ffcf5a" : "#e8573a")
                                 : Qt.hsla(look.base.hslHue, Math.max(0.6, look.base.hslSaturation),
                                           look.backdrop ? 0.68 : 0.52, 1)
    readonly property url art: look.card !== null ? look.card.artwork : ""

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    Rectangle {
        anchors.fill: parent
        color: look.paper
    }

    // The cover over the whole poster, with a veil dark enough for the
    // bill to read on whatever the cover is.
    Item {
        opacity: look.backdrop ? 1 : 0
        anchors.fill: parent

        CardCover {
            anchors.fill: parent
            detail: 2
            art: look.art
            colour: look.base
        }
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(0.08, 0.05, 0.14, 0.42) }
                GradientStop { position: 0.6; color: Qt.rgba(0.08, 0.05, 0.14, 0.66) }
                GradientStop { position: 1.0; color: Qt.rgba(0.08, 0.05, 0.14, 0.86) }
            }
        }
    }

    // The sun: the cover, whole and round, over the horizon, with a ring of
    // the bill's colour and rays behind it.
    Item {
        opacity: look.way === "sun" ? 1 : 0
        anchors.fill: parent

        Repeater {
            model: 7

            Rectangle {
                required property int index

                x: Math.round(look.w / 2 - width / 2)
                y: look.px(614)
                width: look.px(4)
                height: look.px(190)
                color: look.hot
                opacity: 0.35
                transformOrigin: Item.Top
                rotation: 90 + (index + 1) * 22.5
                antialiasing: true
            }
        }
        Rectangle {
            x: Math.round((look.w - width) / 2)
            y: look.px(540)
            width: look.px(148)
            height: width
            radius: width / 2
            color: look.hot
        }
        CardCover {
            x: Math.round((look.w - width) / 2)
            y: look.px(549)
            width: look.px(130)
            height: width
            radius: width / 2
            detail: 2
            art: look.art
            colour: look.base
        }
    }

    // The photo: square, in a white border, stuck on a little askew.
    Rectangle {
        opacity: look.way === "photo" ? 1 : 0
        x: Math.round((look.w - width) / 2)
        y: look.px(543)
        width: look.px(140)
        height: width
        rotation: -2
        antialiasing: true
        color: "#fbf8f1"

        CardCover {
            anchors.fill: parent
            anchors.margins: look.px(8)
            detail: 2
            art: look.art
            colour: look.base
        }
    }

    // The band: the cover cut to a strip right across the poster.
    CardCover {
        opacity: look.way === "band" ? 1 : 0
        y: look.px(540)
        width: look.w
        height: look.px(150)
        detail: 2
        art: look.art
        colour: look.base
    }

    // The ground.
    Rectangle {
        y: look.px(690)
        width: look.w
        height: look.h - y
        color: look.ground
        opacity: look.backdrop ? 0.55 : 1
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
