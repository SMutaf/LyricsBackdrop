import QtQuick

// Psychedelic poster: the late sixties' ballroom handbills -- rings of hot
// colour that make the eye swim, the cover at their heart, the band's name
// in fat swelling letters, and the line being sung on a band across the
// foot. The rings are in the cover's own colours, made louder; while the
// song plays they breathe with the bass and, unless stilled in the
// settings, flow slowly outwards from under the cover and sway about their
// middle, the slow tunnel that makes such posters swim.
//
// Drawn on a poster of 580 by 820 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 580

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#ff6a2a"
    // Three colours from the cover: its darkest, its most colourful and its
    // lightest, pushed to a poster's loudness. The sixties' purple, orange
    // and yellow until the cover is read.
    readonly property var palette: look.card !== null && look.card.palette !== undefined ? look.card.palette : []
    function loudest() {
        let best = null;
        for (let i = 0; i < look.palette.length; ++i) {
            const c = look.palette[i];
            if (best === null || c.hslSaturation * (1 - Math.abs(c.hslLightness - 0.5)) > best.hslSaturation * (1 - Math.abs(best.hslLightness - 0.5))) {
                best = c;
            }
        }
        return best;
    }
    readonly property bool fromCover: look.palette.length >= 2
    readonly property color deep: look.fromCover
                                  ? Qt.hsla(Math.max(0, look.palette[look.palette.length - 1].hslHue),
                                            Math.max(0.45, look.palette[look.palette.length - 1].hslSaturation), 0.15, 1)
                                  : "#2c0e4a"
    readonly property color hot: look.fromCover
                                 ? Qt.hsla(Math.max(0, look.loudest().hslHue), Math.max(0.7, look.loudest().hslSaturation), 0.55, 1)
                                 : "#ff6a2a"
    readonly property color sun: look.fromCover
                                 ? Qt.hsla(Math.max(0, look.palette[0].hslHue), Math.max(0.65, look.palette[0].hslSaturation), 0.7, 1)
                                 : "#ffd23f"

    // How far the rings have flowed, in rings, and the sway's clock: each
    // run by an animation of its own, smooth at whatever rate the desktop
    // is drawn. One ring every three seconds; the sway once round in nine.
    readonly property bool swimming: look.playing && look.card.hypnotic
    property real flow: 0
    property real sway: 0

    NumberAnimation on flow {
        from: 0
        to: 3
        duration: 9000
        loops: Animation.Infinite
        running: look.swimming
    }
    NumberAnimation on sway {
        from: 0
        to: Math.PI * 2
        duration: 9000
        loops: Animation.Infinite
        running: look.swimming
    }

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    CardLevel {
        id: level
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
    }

    Rectangle {
        anchors.fill: parent
        color: look.deep
    }

    // The rings, from the outside in, round the cover.
    Item {
        anchors.fill: parent
        clip: true

        Repeater {
            model: 15

            Rectangle {
                required property int index

                // Outwards by a ring's width as `flow` goes from one whole
                // ring to the next; the colours move on a place each time,
                // so the flow never jumps.
                readonly property real within: look.flow - Math.floor(look.flow)
                // Where this ring is, counted in rings from the outside, as
                // a number that runs on smoothly while the ring grows: when
                // a ring has grown into the place of the one outside it, it
                // is exactly where that one was, size, sway and all, and the
                // hand-over cannot be seen.
                readonly property real place: index - within
                readonly property real ring: (1060 - place * 64 + level.value * 26) * look.u
                readonly property real drift: 7 * look.u * Math.max(0, place) / 15

                x: look.w / 2 - ring / 2 + drift * Math.sin(look.sway + place * 0.45)
                y: look.px(280) - ring / 2 + drift * Math.cos(look.sway * 0.8 + place * 0.45)
                antialiasing: true
                width: ring
                height: ring
                radius: ring / 2
                color: [look.hot, look.sun, look.deep][(index + Math.floor(look.flow)) % 3]
            }
        }
    }

    Rectangle {
        x: look.w / 2 - width / 2
        y: look.px(280) - height / 2
        width: look.px(250)
        height: width
        radius: width / 2
        color: look.deep

        CardCover {
            anchors.fill: parent
            anchors.margins: look.px(12)
            radius: width / 2
            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }
    }

    // The name: swollen, in the deep colour, edged in yellow.
    Text {
        x: look.px(20)
        y: look.px(436)
        width: look.w - look.px(40)
        height: look.px(190)

        text: look.card !== null && look.card.artist !== "" ? look.card.artist : "The Band"
        color: look.deep
        style: Text.Outline
        styleColor: look.sun
        wrapMode: Text.Wrap
        maximumLineCount: 2
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.round(look.px(26))
        lineHeight: 0.9
        font.family: "Shrikhand"
        font.pixelSize: Math.round(look.px(84))
        transform: Scale { origin.y: look.px(95); yScale: 1.18 }
    }

    // The band at the foot, rounded at its ends.
    Rectangle {
        x: look.px(22)
        y: look.px(660)
        width: look.w - look.px(44)
        height: look.px(136)
        radius: height / 2
        color: look.deep
        border.width: look.px(4)
        border.color: look.sun
    }
}
