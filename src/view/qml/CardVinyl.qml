import QtQuick

import lw.view

// Vinyl: a turntable from straight above. A plain plinth, light on a light
// wallpaper and dark on a dark one; the platter and its ring of dots; the
// record, its grooves catching the lamp, with the cover for its label; and
// the arm, which works its way in across the record as the song goes. The
// words have the other half of the plinth to themselves.
//
// The light stays where it is and the label turns under it, as it does on a
// real one: a record's shine does not go round with the record.
//
// Drawn on a plinth of 1120 by 540 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real u: look.width / 1120
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0
    // Drawn at the screen's own pixels, however large those are.
    readonly property real dots: Pixels.ratio

    // None of it moves, so it is drawn once and the picture kept. Not as a
    // layer of its own: what a layer draws is hidden with what it is in, and a
    // card's face is always hidden, being shown as a picture too.
    ShaderEffectSource {
        anchors.fill: parent
        sourceItem: table
        hideSource: false
        live: true
        smooth: true
        textureSize: Qt.size(Math.max(1, Math.round(look.width * look.dots)),
                             Math.max(1, Math.round(look.height * look.dots)))
    }
    Item {
        id: table

        width: look.width
        height: look.height
        visible: false

        ShaderEffect {
            anchors.fill: parent

            property size size: Qt.size(look.width * look.dots, look.height * look.dots)
            property real radius: (look.card !== null ? look.card.corner : 0) * look.dots
            property color room: look.card !== null ? look.card.plinthRoom : "#6b7686"
            property real bright: look.card !== null ? look.card.plinthBright : 0
            property color chosen: look.card !== null ? look.card.plinthOwn : "transparent"

            fragmentShader: "qrc:/lw/view/card_turntable.frag.qsb"
        }
    }

    // The label, turning, and the spindle through it.
    CardCover {
        x: Math.round(278 * look.u - width / 2)
        y: Math.round(look.height / 2 - height / 2)
        width: Math.round(172 * look.u)
        height: width
        radius: width / 2

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#5b6b8c"

        RotationAnimation on rotation {
            running: look.playing
            from: 0
            to: 360
            duration: 8000
            loops: Animation.Infinite
        }
    }
    Rectangle {
        width: Math.max(4, 13 * look.u)
        height: width
        radius: width / 2
        x: 278 * look.u - width / 2
        y: look.height / 2 - height / 2
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#f2f3f4" }
            GradientStop { position: 1.0; color: "#8b8f94" }
        }
    }

    // The arm. Drawn part way in; from the outermost groove it has some six
    // degrees less to go, and by the label some fourteen more.
    ShaderEffect {
        id: arm

        readonly property point corner: Qt.point(-185, 262)

        x: (560 + arm.corner.x) * look.u
        y: (270 - arm.corner.y) * look.u
        width: arm.span.width * look.u
        height: arm.span.height * look.u

        property point origin: arm.corner
        property size span: Qt.size(265, 462)
        property real px: 1 / Math.max(0.01, look.u * look.dots)
        property real metal: look.card !== null && look.card.plinthPale ? 0.62 : 0.46
        property color lug: look.card !== null ? look.card.sparkLow : "#ff6a5c"

        transform: Rotation {
            origin.x: (18 - arm.corner.x) * look.u
            origin.y: (arm.corner.y - 176) * look.u
            angle: -6 + 20 * look.progress
        }

        fragmentShader: "qrc:/lw/view/card_tonearm.frag.qsb"
    }

    CardSong {
        x: Math.round(664 * look.u)
        y: Math.round(56 * look.u)
        width: Math.round(400 * look.u)
        card: look.card
        colour: look.card !== null ? look.card.wordsInk : "#ffffff"
        quiet: 0.8
        titlePx: 25 * look.u
        artistPx: 20 * look.u
    }
}
