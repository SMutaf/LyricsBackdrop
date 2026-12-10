import QtQuick

import "card_specs.js" as Specs

// Cinema: the cover as a frame of film between black bars, darkened towards
// the bottom where the words come up as yellow subtitles; "now showing" in
// the bar above, the song's name and its singer as credits in the bar below,
// and a thin line of how far through the song along the foot of the picture.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("", look.width, look.height)
    readonly property real w: look.width
    readonly property real h: look.height

    Rectangle {
        anchors.fill: parent
        color: "#000000"
    }

    CardCover {
        y: look.p.bar
        width: look.w
        height: look.h - look.p.bar * 2

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#444"
    }

    // Darker towards the bottom, where the subtitles are.
    Rectangle {
        y: look.p.bar
        width: look.w
        height: look.h - look.p.bar * 2
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.15) }
            GradientStop { position: 0.45; color: Qt.rgba(0, 0, 0, 0.3) }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.82) }
        }
    }

    // And at the sides.
    Rectangle {
        y: look.p.bar
        width: look.w
        height: look.h - look.p.bar * 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.55) }
            GradientStop { position: 0.2; color: "transparent" }
            GradientStop { position: 0.8; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.55) }
        }
    }

    // How far through, along the foot of the picture.
    Rectangle {
        y: look.h - look.p.bar - height
        width: look.w * Math.max(0, Math.min(1, look.card !== null ? look.card.progress : 0))
        height: Math.max(2, Math.round(look.h * 0.008))
        color: "#ffd75e"
        opacity: 0.8

        Behavior on width {
            NumberAnimation { duration: 400; easing.type: Easing.OutCubic }
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: (look.p.bar - height) / 2
        text: "NOW  SHOWING"
        color: "#7d7d7d"
        font.family: "Segoe UI"
        font.weight: Font.DemiBold
        font.pixelSize: Math.max(7, Math.round(look.h * 0.04))
        font.letterSpacing: (Math.max(7, Math.round(look.h * 0.04))) * 0.45
    }

    Text {
        x: look.w * 0.05
        width: look.w * 0.55
        y: look.h - look.p.bar + (look.p.bar - height) / 2
        text: look.card !== null ? look.card.title.toUpperCase() : ""
        color: "#ffffff"
        elide: Text.ElideRight
        font.family: "Segoe UI"
        font.weight: Font.Bold
        font.pixelSize: Math.max(7, Math.round(look.h * 0.048))
        font.letterSpacing: (Math.max(7, Math.round(look.h * 0.048))) * 0.3
    }

    Text {
        x: look.w * 0.6
        width: look.w * 0.35
        y: look.h - look.p.bar + (look.p.bar - height) / 2
        text: look.card !== null ? look.card.artist : ""
        color: "#9a9a9a"
        elide: Text.ElideLeft
        horizontalAlignment: Text.AlignRight
        font.family: "Segoe UI"
        font.italic: true
        font.pixelSize: Math.max(7, Math.round(look.h * 0.042))
    }
}
