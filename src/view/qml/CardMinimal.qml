import QtQuick

import "card_specs.js" as Specs

// Minimal: white paper inside a heavy black frame, the words set large and
// black to the left, and under a black rule at the foot the cover, small,
// beside the song's name and its singer.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("", look.width, look.height)
    readonly property real w: look.width

    Rectangle {
        anchors.fill: parent
        color: "#fbfbf9"
    }

    // The frame.
    Rectangle {
        anchors.fill: parent
        anchors.margins: look.p.inset
        color: "transparent"
        border.width: Math.max(2, Math.round(look.w * 0.012))
        border.color: "#111111"
    }

    // What is happening, at the head, with the cover's colour beside it.
    Text {
        id: head

        x: look.p.margin
        y: look.p.margin - look.w * 0.01
        text: look.card !== null && look.card.spinning ? "NOW PLAYING" : "PAUSED"
        color: "#8a8a8a"
        font.family: "Segoe UI"
        font.weight: Font.DemiBold
        font.pixelSize: Math.max(7, Math.round(look.w * 0.028))
        font.letterSpacing: (Math.max(7, Math.round(look.w * 0.028))) * 0.3
    }

    Rectangle {
        anchors.verticalCenter: head.verticalCenter
        x: look.w - look.p.margin - width
        width: Math.round(look.w * 0.03)
        height: width
        color: look.card !== null ? look.card.base : "#888"
    }

    // The foot: a rule, and under it what is playing.
    Rectangle {
        id: rule

        x: look.p.margin
        y: look.height - look.p.margin - look.p.minimalFoot
        width: look.w - look.p.margin * 2
        height: Math.max(2, Math.round(look.w * 0.007))
        color: "#111111"
    }

    CardCover {
        id: thumb

        x: look.p.margin
        y: rule.y + look.w * 0.045
        width: look.p.minimalFoot - look.w * 0.045
        height: width

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#888"
    }

    Column {
        x: thumb.x + thumb.width + look.w * 0.04
        y: thumb.y - look.w * 0.006
        width: look.w - look.p.margin - x
        spacing: look.w * 0.008

        Text {
            width: parent.width
            text: look.card !== null ? look.card.title : ""
            color: "#111111"
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            lineHeight: 0.95
            font.family: "Segoe UI"
            font.weight: Font.Black
            font.pixelSize: Math.round(look.w * 0.045)
        }

        Text {
            width: parent.width
            text: look.card !== null ? look.card.artist : ""
            color: "#666666"
            elide: Text.ElideRight
            font.family: "Segoe UI"
            font.pixelSize: Math.round(look.w * 0.033)
        }
    }
}
