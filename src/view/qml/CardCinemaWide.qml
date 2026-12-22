import QtQuick

import "card_specs.js" as Specs

// Cinema, the wide one: the cover as a frame of film across the whole card,
// 2.39 to one, with no bars and no yellow. Its light spreads as it does in
// film, the grain lies over it, and it darkens towards the foot, where the
// words come up as subtitles over the song and its singer. How far through is
// a thin line of light along the bottom edge.
//
// Drawn on a frame of 1160 by 486 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real u: look.height / 486

    Item {
        id: frame

        width: look.width
        height: look.height
        visible: false

        CardCover {
            anchors.fill: parent
            art: look.card !== null ? look.card.artwork : ""
            colour: look.card !== null ? look.card.base : "#5b6b8c"
            noteAt: 0.32
        }
    }

    // Nothing in it moves, so the film is drawn once and the picture kept, as
    // the vinyl card's turntable is.
    ShaderEffectSource {
        anchors.fill: parent
        sourceItem: film
        hideSource: false
        live: true
        smooth: true
        textureSize: Qt.size(Math.max(1, Math.round(look.width * Screen.devicePixelRatio)),
                             Math.max(1, Math.round(look.height * Screen.devicePixelRatio)))
    }
    Item {
        id: film

        width: look.width
        height: look.height
        visible: false

        ShaderEffect {
            anchors.fill: parent

            property var picture: ShaderEffectSource {
                sourceItem: frame
                hideSource: false
                live: true
                smooth: true
                mipmap: true
            }
            property size size: Qt.size(width, height)

            fragmentShader: "qrc:/lw/view/card_film.frag.qsb"
        }
    }

    CardFill {
        width: look.width
        share: look.card !== null ? look.card.progress : 0
        height: Math.max(2, Math.round(4 * look.u))
        y: look.height - height
        color: look.card !== null ? look.card.sparkHigh : "#ffb866"
    }

    CardRim {
        anchors.fill: parent
        radius: look.card !== null ? look.card.corner : 0
        base: 0.05
        facing: 0.22
    }

    component Credit: Text {
        y: Math.round(look.height - 24 * look.u - height)
        color: "#ffffff"
        opacity: 0.85
        font.family: Specs.face
        font.pixelSize: Math.max(8, Math.round(19 * look.u))
    }
    Credit {
        x: Math.round(36 * look.u)
        width: look.width * 0.55
        text: look.card !== null ? look.card.title : ""
        elide: Text.ElideRight
    }
    Credit {
        x: look.width - width - Math.round(36 * look.u)
        width: look.width * 0.34
        text: look.card !== null ? look.card.artist : ""
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignRight
    }
}
