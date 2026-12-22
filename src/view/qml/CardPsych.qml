import QtQuick

// Psychedelic poster: the late sixties' ballroom handbills. Rings of five
// hot colours poured like ink round the cover, further out of shape the
// further out, and two pools of the darkest that carry the words: the band's
// name in fat swelling letters above, the line being sung and the song below.
// The pools are part of the pattern, so nothing is laid over the rings to
// make the words read.
//
// The colours are the cover's own, made louder; while the song plays they
// breathe with it and, unless stilled in the settings, flow slowly outwards
// from under the cover and sway, the slow tunnel that makes such posters swim.
//
// Drawn on a poster of 600 by 840 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real u: look.width / 600
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property bool swimming: look.playing && look.card.hypnotic

    // The five, the darkest first.
    readonly property var inks: look.card !== null ? look.card.inks
                                                   : ["#210e38", "#f2454d", "#ffb35c", "#cc2b66", "#ffe6bd"]

    // How many rings have flowed out, five of them being once round the
    // colours, and the sway's clock.
    property real flow: 0
    property real sway: 0

    NumberAnimation on flow {
        from: 0
        to: 5
        duration: 20000
        loops: Animation.Infinite
        running: look.swimming
    }
    NumberAnimation on sway {
        from: 0
        to: Math.PI * 2
        duration: 18000
        loops: Animation.Infinite
        running: look.swimming
    }

    CardLevel {
        id: level
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
    }

    ShaderEffect {
        anchors.fill: parent

        property size size: Qt.size(width * Screen.devicePixelRatio, height * Screen.devicePixelRatio)
        property color c0: look.inks[0]
        property color c1: look.inks[1]
        property color c2: look.inks[2]
        property color c3: look.inks[3]
        property color c4: look.inks[4]
        property real flow: look.flow
        property real sway: look.sway
        property real loud: level.value

        fragmentShader: "qrc:/lw/view/card_swirl.frag.qsb"
    }

    CardCover {
        x: Math.round(look.width / 2 - width / 2)
        y: Math.round(348 * look.u - height / 2)
        width: Math.round(244 * look.u)
        height: width
        radius: width / 2

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#ff6a2a"
    }

    Text {
        x: Math.round(36 * look.u)
        y: Math.round(20 * look.u)
        width: look.width - x * 2
        height: Math.round(94 * look.u)

        text: look.card !== null && look.card.artist !== "" ? look.card.artist : "The Band"
        color: look.inks[4]
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.max(8, Math.round(26 * look.u))
        lineHeight: 0.86
        font.family: "Shrikhand"
        font.pixelSize: Math.max(8, Math.round(59 * look.u))
    }

    Text {
        x: Math.round(52 * look.u)
        y: Math.round(look.height - 22 * look.u - height)
        width: look.width - x * 2

        text: look.card !== null ? look.card.title : ""
        color: look.card !== null ? look.card.lit(look.inks[1], 0.68) : look.inks[1]
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        font.family: "Shrikhand"
        font.pixelSize: Math.max(8, Math.round(20 * look.u))
    }
}
