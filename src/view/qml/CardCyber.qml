import QtQuick

// Cyberpunk: a plate of near-black glass with two of its corners cut away and
// a neon edge running from cyan to magenta. The cover is in a six-sided frame
// that fills as the song goes, the song's name stands split in the two colours
// as if the signal were breaking up, the words glow in cyan, and along the
// foot the music climbs in short steps of light over the time.
//
// One of three ways to draw the cyberpunk card, chosen in its settings: this
// plate, a data shard (CardCyberShard) and a neon sign (CardCyberSign).
//
// The light its edge throws on the wallpaper is under the card, in LyricCard.
CardPlate {
    id: look

    look: "cyber"
    counting: true

    readonly property color cyan: look.card !== null ? look.card.keyed("#00e5ff", false) : "#00e5ff"
    readonly property color pink: "#ff2d95"

    ShaderEffect {
        anchors.fill: parent

        property real room: 0
        property real px: 1 / look.u
        property real along: look.progress
        property real strength: 1
        property color low: look.cyan
        property color high: look.pink

        fragmentShader: "qrc:/lw/view/card_neon.frag.qsb"
    }

    CardCover {
        id: picture

        width: look.at(280)
        height: width
        visible: false
        art: look.art
        colour: look.base
    }
    ShaderEffect {
        x: look.at(214) - width / 2
        y: look.at(246) - height / 2
        width: picture.width
        height: width

        property var source: ShaderEffectSource {
            sourceItem: picture
            hideSource: false
            live: true
            smooth: true
            textureSize: Qt.size(Math.max(1, Math.ceil(picture.width * Screen.devicePixelRatio)),
                                 Math.max(1, Math.ceil(picture.height * Screen.devicePixelRatio)))
        }
        readonly property size size: Qt.size(width, height)
        property real unit: look.u

        fragmentShader: "qrc:/lw/view/card_hex.frag.qsb"
    }

    Repeater {
        model: [{ colour: look.cyan, by: -2.5, seen: 0.85 }, { colour: look.pink, by: 2.5, seen: 0.9 },
                { colour: "#f2f8ff", by: 0, seen: 1 }]

        CardType {
            required property var modelData

            u: look.u
            x: look.at(420) + modelData.by * look.u
            width: look.at(690)
            down: 60
            tall: 74
            size: 58
            spaced: 0.005
            text: look.capitals(look.title)
            color: modelData.colour
            opacity: modelData.seen
            font.family: "Oswald"
            font.weight: Font.Bold
        }
    }
    CardType {
        u: look.u
        x: look.at(421)
        width: look.at(690)
        down: 136
        tall: 38
        size: 24
        spaced: 0.02
        text: look.artist
        color: Qt.lighter(look.pink, 1.22)
        font.family: "Space Mono"
        font.weight: Font.Bold
    }

    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 66
    }
    // How high each column stands, a pixel to a column, for the shader.
    Item {
        id: heights

        width: bands.count
        height: 1
        visible: false

        Repeater {
            model: bands.count

            Rectangle {
                required property int index

                x: index
                width: 1
                height: 1
                color: Qt.rgba(bands.at(index), 0, 0, 1)
            }
        }
    }
    ShaderEffect {
        x: look.at(46)
        y: look.at(468)
        width: Math.round(68 * 16 * look.u)
        height: Math.round(15 * 8 * look.u)

        property var levels: ShaderEffectSource {
            sourceItem: heights
            hideSource: false
            live: true
            smooth: false
            textureSize: Qt.size(bands.count, 1)
        }
        readonly property size size: Qt.size(width, height)
        property size many: Qt.size(bands.count, 13)
        property size fills: Qt.size(0.75, 0.625)
        property color low: look.cyan
        property color high: look.pink

        fragmentShader: "qrc:/lw/view/card_steps.frag.qsb"
    }

    CardType {
        u: look.u
        x: look.at(96)
        width: look.at(80)
        down: 604
        tall: 36
        size: 21
        text: look.clock
        color: Qt.lighter(look.cyan, 1.15)
        font.family: "Space Mono"
        font.weight: Font.Bold
    }
    CardType {
        u: look.u
        x: look.at(1018)
        width: look.at(100)
        down: 604
        tall: 36
        size: 21
        horizontalAlignment: Text.AlignRight
        text: look.songLength
        color: Qt.lighter(look.cyan, 1.15)
        font.family: "Space Mono"
        font.weight: Font.Bold
    }
    Rectangle {
        id: rail

        x: look.at(178)
        y: look.at(622)
        width: look.at(look.songLength === "" ? 940 : 852)
        height: look.px(3)
        color: "#2b3550"

        CardFill {
            y: Math.round((parent.height - height) / 2)
            width: parent.width
            share: look.progress
            height: look.px(5)
            color: look.cyan
        }
        Rectangle {
            x: parent.width * look.progress - width / 2
            antialiasing: true
            y: Math.round((parent.height - height) / 2)
            width: look.px(6)
            height: look.px(17)
            color: "white"
        }
    }
}
