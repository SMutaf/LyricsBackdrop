import QtQuick

// A festival's poster, screen-printed: a sky at dusk running down through the
// cover's colours, the sun going behind three rows of hills with thin rings
// round it, and the line being sung set as the headliner, its rows as wide as
// the bill. Under it come the line that follows and the one before, as the
// smaller names on a bill do; over it are the day and who is playing, and the
// song is named on the hills.
//
// The cover is in it if the card's setting says so: over the whole poster, in
// the sun, as a photograph stuck on, or as a band across the sky.
//
// What the setting changes is faded in and out rather than hidden: drawn into
// the card's picture, a part that starts hidden can fail to be drawn when it
// is shown.
CardPlate {
    id: look

    look: "festival"
    telling: true

    readonly property string way: look.card !== null ? look.card.festivalCover : "hills"

    // The poster's inks: the cover's colours, each as light as its place on
    // the poster asks, so that the bill reads whatever the cover is. A cover
    // with no colour in it leaves the poster its own.
    readonly property bool grey: look.base.hslHue < 0 || look.base.hslSaturation < 0.1
    readonly property var own: ["#ffd793", "#ff9a72", "#e2565a", "#a8325f", "#4a1b58"]
    function ink(at, rich, light) {
        const from = look.grey || look.tones.length < 5 ? Qt.color(look.own[at]) : look.tones[at];
        return look.weighed(from, rich, light);
    }

    readonly property color coral: look.ink(1, 0.85, 0.42)
    readonly property color pale: look.ink(0, 0.8, 0.72)

    component Evening: ShaderEffect {
        anchors.fill: parent

        property real px: 1 / look.u
        property color s0: look.ink(4, 0.58, 0.012)
        property color s1: look.mixed(look.ink(4, 0.62, 0.032), look.ink(3, 0.5, 0.032))
        property color s2: look.ink(3, 0.6, 0.1)
        property color s3: look.ink(2, 0.72, 0.24)
        property color u0: look.ink(0, 0.9, 0.77)
        property color u1: look.mixed(look.ink(0, 0.95, 0.56), look.ink(1, 0.95, 0.56))
        property color u2: look.ink(1, 0.95, 0.38)
        property color h0: look.ink(2, 0.86, 0.27)
        property color h1: look.ink(3, 0.62, 0.13)
        property color h2: look.mixed(look.ink(3, 0.45, 0.045), look.ink(4, 0.45, 0.045))
        property color h3: look.ink(4, 0.5, 0.012)

        fragmentShader: "qrc:/lw/view/card_dusk.frag.qsb"
    }

    Evening {
        property real hills: 0
        property real sun: look.way === "hills" ? 1 : 0
    }

    // The cover over all of it, under a veil that lets the bill be read.
    Item {
        anchors.fill: parent
        opacity: look.way === "backdrop" ? 1 : 0

        CardCover {
            anchors.fill: parent
            art: look.art
            colour: look.base
        }
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(0.07, 0.03, 0.11, 0.6) }
                GradientStop { position: 0.55; color: Qt.rgba(0.07, 0.03, 0.11, 0.62) }
                GradientStop { position: 0.8; color: Qt.rgba(0.07, 0.03, 0.11, 0.18) }
                GradientStop { position: 1.0; color: Qt.rgba(0.07, 0.03, 0.11, 0.72) }
            }
        }
    }

    // Across the sky, the hills in front of it.
    CardCover {
        y: look.at(616)
        width: look.w
        height: look.at(230)
        opacity: look.way === "band" ? 1 : 0
        art: look.art
        colour: look.base
    }

    // The sun itself.
    CardCover {
        x: look.at(330) - width / 2
        y: look.at(788) - width / 2
        width: look.at(352)
        height: width
        radius: width / 2
        opacity: look.way === "sun" ? 1 : 0
        art: look.art
        colour: look.base
    }

    Evening {
        property real hills: 1
        property real sun: 0

        opacity: look.way === "backdrop" ? 0 : 1
    }

    // Stuck on, a little askew.
    Item {
        x: look.at(222)
        y: look.at(612)
        width: look.at(216)
        height: width
        rotation: -3
        opacity: look.way === "photo" ? 1 : 0

        CardEdge {
            anchors.fill: parent
            outside: true
            blur: look.px(12)
            down: look.px(4)
            tone: Qt.rgba(0.08, 0.02, 0.1, 0.5)
        }
        Rectangle {
            anchors.fill: parent
            antialiasing: true
            color: "#fbf8f1"
        }
        CardCover {
            anchors.fill: parent
            anchors.margins: look.px(10)
            detail: 2
            art: look.art
            colour: look.base
        }
    }

    CardInk {
        anchors.fill: parent
        unit: look.u
        fine: look.fine
        wear: 0.62

        CardType {
            u: look.u
            x: look.at(30)
            width: look.at(600)
            down: 36
            tall: 32
            size: 20
            spaced: 0.02
            horizontalAlignment: Text.AlignHCenter
            text: Qt.formatDate(look.now, "dddd d MMMM")
            color: look.pale
            font.family: "Space Mono"
            font.weight: Font.Bold
        }
        CardType {
            u: look.u
            x: look.at(30)
            width: look.at(600)
            down: 74
            tall: 66
            size: 44
            spaced: 0.035
            horizontalAlignment: Text.AlignHCenter
            text: look.capitals(look.artist)
            color: look.coral
            font.family: "Oswald"
            font.weight: Font.DemiBold
        }

        CardLine {
            card: look.card
            capitals: true
            x: look.at(30)
            y: look.at(504)
            width: look.at(600)
            height: look.at(56)
            size: look.pt(37)
            smallest: 0.6
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: look.coral
            font.family: "Oswald"
            font.weight: Font.DemiBold
            font.letterSpacing: 0.015 * look.pt(37)
        }
        CardLine {
            card: look.card
            by: -1
            capitals: true
            x: look.at(30)
            y: look.at(558)
            width: look.at(600)
            height: look.at(38)
            size: look.pt(25)
            smallest: 0.7
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: "#f3cdb8"
            font.family: "Oswald"
            font.letterSpacing: 0.02 * look.pt(25)
        }

        CardType {
            u: look.u
            x: look.at(30)
            width: look.at(600)
            down: 856
            tall: 42
            size: 29
            smallest: 0.55
            horizontalAlignment: Text.AlignHCenter
            text: look.capitals(look.title)
            color: look.pale
            font.family: "Bungee"
        }
    }
}
