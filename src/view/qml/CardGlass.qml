import QtQuick

// Glass: a slab of calm, frosted glass lying on the desktop, the cover set
// into it with the same room on three sides, and beside it the song, the
// words and how far through. Nothing on it but the glass, which is made of
// the wallpaper, and the cover, whose light falls into the glass round it.
//
// Drawn on a pane of 960 by 456 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real h: look.height
    readonly property real u: look.height / 456

    readonly property real inset: Math.round(24 * look.u)
    readonly property real side: look.height - look.inset * 2
    readonly property real coverRadius: Math.max(3 * look.u, (look.card !== null ? look.card.corner : 0) - look.inset)
    readonly property real textLeft: Math.round(480 * look.u)

    GlassPane {
        id: pane

        anchors.fill: parent
        card: look.card
        radius: look.card !== null ? look.card.corner : 0
        bevel: 44 * look.u
        frost: 24 * look.u
        tintColour: look.card !== null ? look.card.glassTint : "#1c1e24"
        tintAmount: 0.40
        tintUnderWords: 0.17
        wordsFrom: -15 * look.u
        coverBox: Qt.vector4d(look.inset + look.side / 2 - look.width / 2, 0, look.side / 2, look.coverRadius)
        coverColour: look.card !== null ? look.card.base : "black"
        coverGlow: 0.22
    }

    CardCover {
        x: look.inset
        y: look.inset
        width: look.side
        height: look.side
        radius: look.coverRadius

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#5b6b8c"
    }
    CardRim {
        x: look.inset
        y: look.inset
        width: look.side
        height: look.side
        radius: look.coverRadius
        base: 0.09
        facing: 0.3
    }

    CardSong {
        x: look.textLeft
        y: Math.round(44 * look.u)
        width: Math.round(440 * look.u)
        card: look.card
        titlePx: 25 * look.u
        artistPx: 20 * look.u
    }

    // How far through, under the words.
    Rectangle {
        x: look.textLeft
        y: Math.round(394 * look.u)
        width: Math.round(432 * look.u)
        height: Math.max(2, Math.round(5 * look.u))
        radius: height / 2
        color: Qt.rgba(1, 1, 1, 0.26)

        Rectangle {
            width: Math.max(parent.height, parent.width * (look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0))
            height: parent.height
            radius: parent.radius
            color: "#ffffff"
        }
    }
}
