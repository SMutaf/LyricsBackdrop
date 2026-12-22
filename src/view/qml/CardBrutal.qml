import QtQuick

import "card_specs.js" as Specs

// Neo-brutalism: one flat loud colour, nearest the cover's of a set of them,
// black borders as thick as a thumb and a hard block of black for a shadow,
// with nothing on it soft, rounded or lit. The cover sits on a block of its
// own beside the song's name in fat capitals, the line being sung fills the
// width under them, and the bar at the foot runs the whole width as the song
// goes.
CardPlate {
    id: look

    look: "brutal"
    counting: true

    readonly property color loud: Specs.flatColour(look.base)
    readonly property color black: "#0b0b0b"

    Rectangle {
        anchors.fill: parent
        color: look.loud
        border.width: look.px(8)
        border.color: look.black
    }

    Rectangle {
        width: look.w
        height: look.at(66)
        color: look.black
    }
    CardType {
        u: look.u
        x: look.at(34)
        width: look.at(420)
        down: 0
        tall: 64
        size: 27
        spaced: -0.02
        text: "Now playing"
        color: look.loud
        font.family: "Space Mono"
        font.weight: Font.Bold
    }
    CardType {
        u: look.u
        x: look.at(454)
        width: look.at(216)
        down: 0
        tall: 64
        size: 27
        spaced: -0.02
        horizontalAlignment: Text.AlignRight
        text: look.timed("/")
        color: look.loud
        font.family: "Space Mono"
        font.weight: Font.Bold
    }

    Rectangle {
        x: look.at(50)
        y: look.at(112)
        width: look.at(214)
        height: width
        color: look.black
    }
    Rectangle {
        x: look.at(36)
        y: look.at(98)
        width: look.at(214)
        height: width
        color: look.black

        CardCover {
            anchors.fill: parent
            anchors.margins: look.px(6)
            art: look.art
            colour: look.base
        }
    }

    Text {
        x: look.at(288)
        y: look.at(94)
        width: look.at(386)
        height: look.at(166)
        text: look.capitals(look.title)
        textFormat: Text.PlainText
        color: look.black
        wrapMode: Text.Wrap
        maximumLineCount: 3
        elide: Text.ElideRight
        fontSizeMode: Text.Fit
        minimumPixelSize: look.pt(26)
        lineHeight: 0.84
        font.family: "Archivo Black"
        font.pixelSize: look.pt(46)
        font.letterSpacing: -0.045 * look.pt(46)
    }
    Rectangle {
        x: look.at(288)
        y: look.at(274)
        width: Math.min(look.at(386), singer.implicitWidth + look.at(24))
        height: look.at(38)
        color: look.black
        opacity: look.artist !== "" ? 1 : 0

        Text {
            id: singer

            x: look.at(12)
            width: Math.min(implicitWidth, look.at(362))
            height: parent.height
            verticalAlignment: Text.AlignVCenter
            text: look.artist
            textFormat: Text.PlainText
            elide: Text.ElideRight
            color: look.loud
            font.family: "Space Mono"
            font.weight: Font.Bold
            font.pixelSize: look.pt(22)
        }
    }

    Rectangle {
        y: look.at(346)
        width: look.w
        height: look.px(8)
        color: look.black
    }

    CardLine {
        card: look.card
        x: look.at(36)
        y: look.at(706)
        width: look.at(630)
        height: look.at(74)
        size: look.pt(27)
        smallest: 0.8
        wrapMode: Text.Wrap
        maximumLineCount: 2
        lineHeight: 0.82
        verticalAlignment: Text.AlignVCenter
        color: look.black
        font.family: "Space Mono"
        font.weight: Font.Bold
        font.letterSpacing: -0.03 * look.pt(27)
    }

    Rectangle {
        id: bar

        x: look.at(36)
        y: look.at(794)
        width: look.at(630)
        height: look.at(54)
        color: "white"
        border.width: look.px(8)
        border.color: look.black

        Rectangle {
            width: knob.x + knob.width / 2
            height: parent.height
            color: look.black
        }
        Rectangle {
            id: knob

            x: (bar.width - width) * look.progress
            antialiasing: true
            width: look.at(38)
            height: parent.height
            color: look.loud
            border.width: look.px(8)
            border.color: look.black
        }
    }
}
