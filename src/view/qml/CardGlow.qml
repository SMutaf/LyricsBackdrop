import QtQuick

// The light a bright card throws on the wallpaper round it, in the colours
// nearest each edge. Lies under the card and reaches past it; what is put
// inside is the card's colours, drawn very small and never seen itself.
Item {
    id: glow

    property Item card
    property real reach: 80
    // On a light wallpaper, and on a dark one.
    property real strengthOnLight: 0.3
    property real strengthOnDark: 0.6
    // Light itself, a lamp's, which only ever makes the wallpaper lighter: not
    // a colour lying on it, which on a light one would be a stain.
    property bool lamp: false

    default property alias colours: small.data

    readonly property real room: Math.round(glow.reach * 3)
    readonly property real light: glow.card !== null ? glow.card.wallBright : 0

    Item {
        id: small

        width: 64
        height: glow.width > 0 ? Math.max(8, Math.round(64 * glow.height / glow.width)) : 64
        visible: false
    }

    ShaderEffect {
        x: -glow.room
        y: -glow.room
        width: glow.width + glow.room * 2
        height: glow.height + glow.room * 2

        property var picture: ShaderEffectSource {
            sourceItem: small
            hideSource: false
            live: true
            smooth: true
        }

        property size size: Qt.size(width, height)
        property size card: Qt.size(glow.width, glow.height)
        property real radius: glow.card !== null ? glow.card.corner : 0
        property real reach: glow.reach
        property real strength: glow.strengthOnDark + (glow.strengthOnLight - glow.strengthOnDark) * glow.light
        property real bright: glow.lamp ? -0.9 : glow.light

        fragmentShader: "qrc:/lw/view/card_glow.frag.qsb"
    }
}
