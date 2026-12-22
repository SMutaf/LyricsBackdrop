import QtQuick

import "card_specs.js" as Specs

// Capsule: two drops of glass run into one. The round one holds the cover,
// turning slowly, with the song's progress as a ring round it; the long one
// the song and the line being sung, and at its end seven bars that move with
// the music, each with its own part of it.
//
// Drawn on a strip of 1080 by 168 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real u: look.height / 168
    readonly property bool playing: look.card !== null && look.card.spinning

    readonly property color low: look.card !== null ? look.card.sparkLow : "#ff5c54"
    readonly property color high: look.card !== null ? look.card.sparkHigh : "#ffb866"

    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 7
    }

    // The disc's turn, a slow one: a record's speed would only blur it.
    property real turn: 0
    FrameAnimation {
        running: look.playing
        onTriggered: look.turn = (look.turn + Math.min(0.1, Math.max(0, frameTime)) * 18) % 360
    }

    GlassPane {
        anchors.fill: parent
        card: look.card
        bevel: 34 * look.u
        frost: 20 * look.u
        tintColour: look.card !== null ? look.card.glassTint : "#1c1e24"
        tintAmount: 0.54
        drops: look.card !== null ? look.card.capsuleDrops : Qt.vector4d(0, 0, 0, 0)
        neck: look.card !== null ? look.card.capsuleNeck : 0
    }

    // --- the round one -----------------------------------------------------------

    CardCover {
        x: look.height / 2 - width / 2
        y: x
        width: Math.round(122 * look.u)
        height: width
        radius: width / 2
        rotation: look.turn

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#5b6b8c"
    }

    ShaderEffect {
        x: look.height / 2 - width / 2
        y: x
        width: Math.round(152 * look.u)
        height: width

        property real side: width
        property real thick: Math.max(1.5, 5.2 * look.u)
        property real share: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0
        property real faint: 0.22
        property color from: look.high
        property color to: look.low

        fragmentShader: "qrc:/lw/view/card_ring.frag.qsb"
    }

    // --- the long one ------------------------------------------------------------

    Text {
        x: Math.round(236 * look.u)
        y: Math.round(45 * look.u)
        width: Math.round(690 * look.u)
        text: look.card === null ? ""
              : look.card.artist === "" ? look.card.title
              : look.card.title === "" ? look.card.artist : look.card.title + ", " + look.card.artist
        color: "#ffffff"
        opacity: 0.8
        elide: Text.ElideRight
        font.family: Specs.face
        font.pixelSize: Math.max(8, Math.round(20 * look.u))
    }

    Repeater {
        model: 7

        Rectangle {
            required property int index

            width: Math.max(2, 6.8 * look.u)
            height: (18 + 54 * Math.min(1, bands.at(index))) * look.u
            radius: width / 2
            x: (1006 + (index - 3) * 13) * look.u - width / 2
            y: (look.height - height) / 2
            antialiasing: true
            gradient: Gradient {
                GradientStop { position: 0.0; color: look.high }
                GradientStop { position: 1.0; color: look.low }
            }
        }
    }
}
