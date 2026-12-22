import QtQuick

import "card_specs.js" as Specs

// Floating: no card at all. The cover, the song and its singer, and the words
// large and heavy straight on the wallpaper, which behind them is only out of
// focus and a little deeper in its own colour (CardVeil, under this). Along the
// foot the music runs in thin bars through the cover's colours.
CardPlate {
    id: look

    look: "float"

    readonly property color c0: look.card !== null ? look.card.sparkHigh : "#ffd48a"
    readonly property color c1: look.card !== null ? look.card.lit(look.card.tones[1], 0.72) : "#ff8d78"
    readonly property color c2: look.card !== null ? look.card.sparkLow : "#ff6f92"
    function between(a, b, t) {
        return Qt.rgba(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, 1);
    }

    CardEdge {
        width: look.at(132)
        height: width
        radius: look.at(20)
        outside: true
        blur: 22 * look.u
        down: 9 * look.u
        tone: Qt.rgba(0, 0.03, 0.12, look.card !== null ? 0.75 * look.card.shadow : 0.45)
    }
    CardCover {
        width: look.at(132)
        height: width
        radius: look.at(20)
        art: look.art
        colour: look.base
    }
    Rectangle {
        width: look.at(132)
        height: width
        radius: look.at(20)
        color: "transparent"
        border.width: look.px(1)
        border.color: Qt.rgba(1, 1, 1, 0.22)
        antialiasing: true
    }

    CardType {
        u: look.u
        x: look.at(160)
        width: look.at(1100)
        down: 25
        tall: 46
        size: 35
        spaced: -0.015
        text: look.title
        color: "white"
        font.family: Specs.face
        font.weight: Font.Bold
    }
    CardType {
        u: look.u
        x: look.at(160)
        width: look.at(1100)
        down: 69
        tall: 34
        size: 25
        text: look.artist
        color: Qt.rgba(1, 1, 1, 0.86)
        font.family: Specs.face
    }

    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 96
    }
    Repeater {
        model: bands.count

        Rectangle {
            required property int index

            readonly property real along: index / (bands.count - 1)

            x: (index * 1280 / bands.count + 2) * look.u
            width: 7.6 * look.u
            height: Math.min(92, 7.6 + 84 * Math.pow(bands.at(index), 1.1)) * look.u
            y: look.h - height
            radius: width / 2
            antialiasing: true
            color: along < 0.5 ? look.between(look.c0, look.c1, along * 2) : look.between(look.c1, look.c2, along * 2 - 1)
        }
    }
}
