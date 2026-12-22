import QtQuick

// An album print: the cover, the five colours it is made of in a row of
// swatches under it with their codes, the song and its singer, a rule that
// fills as the song goes, and the line being sung.
CardPlate {
    id: look

    look: "palette"

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 81
        base: "#f6f4ee"
        clouds: 3
        grain: 3.5
    }

    CardCover {
        x: look.at(36)
        y: look.at(36)
        width: look.at(588)
        height: look.at(470)
        art: look.art
        colour: look.base
        detail: look.fine
    }

    Repeater {
        model: look.tones.length > 0 ? look.tones : [look.base]

        Rectangle {
            id: swatch

            required property color modelData
            required property int index

            readonly property int many: Math.max(1, look.tones.length)
            readonly property real wide: (588 - 8 * (swatch.many - 1)) / swatch.many
            readonly property real bright: 0.2126 * Math.pow(modelData.r, 2.2) + 0.7152 * Math.pow(modelData.g, 2.2)
                                           + 0.0722 * Math.pow(modelData.b, 2.2)

            x: look.at(36 + swatch.index * (swatch.wide + 8))
            y: look.at(514)
            width: look.at(36 + swatch.index * (swatch.wide + 8) + swatch.wide) - x
            height: look.at(88)
            color: swatch.modelData

            CardType {
                u: look.u
                x: look.at(9)
                width: parent.width - look.at(12)
                down: 60
                tall: 22
                size: 14
                spaced: -0.02
                text: swatch.modelData.toString().slice(-6).toUpperCase()
                // Its own colour, as deep or as light as it takes to be read.
                color: swatch.bright > 0.3
                       ? Qt.hsla(Math.max(0, swatch.modelData.hslHue), swatch.modelData.hslSaturation * 0.7, 0.19, 1)
                       : swatch.bright > 0.25 ? "#1b1210" : "#ffffff"
                font.family: "Space Mono"
                font.weight: Font.Bold
            }
        }
    }

    CardType {
        id: name

        u: look.u
        x: look.at(36)
        width: Math.min(implicitWidth + 2, look.at(560) - Math.min(look.at(220), singer.implicitWidth))
        down: 622
        tall: 44
        size: 31
        spaced: -0.02
        text: look.title
        color: "#111111"
        font.weight: Font.ExtraBold
    }
    CardType {
        id: singer

        u: look.u
        x: name.x + name.width + look.at(24)
        width: look.at(624) - x
        down: 626
        tall: 40
        size: 23
        horizontalAlignment: Text.AlignRight
        text: look.artist
        color: "#5e5a53"
    }

    Rectangle {
        x: look.at(36)
        y: look.at(682)
        width: look.at(588)
        height: look.px(2)
        color: "#bdb7aa"
    }
    CardFill {
        x: look.at(36)
        y: look.at(683) - Math.round(height / 2)
        width: look.at(588)
        share: look.progress
        least: look.px(8)
        height: look.px(8)
        color: "#111111"
    }
}
