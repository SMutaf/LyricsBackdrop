import QtQuick

// Gradient: the cover's five colours as one soft field, each on its own side
// of the card and drifting slowly, and nothing on it but the words, large.
// The field swells a little with the bass; the card's light falls on the
// wallpaper round it (see CardGlow, which the card lays under this).
//
// Drawn on a card of 620 by 660 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real u: look.width / 620
    readonly property bool playing: look.card !== null && look.card.spinning

    CardLevel {
        id: level
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
    }

    CardField {
        anchors.fill: parent
        tones: look.card !== null ? look.card.tones : []
        drift: look.card !== null ? look.card.drift : 0
        swell: level.value
    }

    CardRim {
        anchors.fill: parent
        radius: look.card !== null ? look.card.corner : 0
        base: 0.07
        facing: 0.34
    }

    CardSong {
        x: Math.round(52 * look.u)
        y: Math.round(48 * look.u)
        width: Math.round(516 * look.u)
        card: look.card
        titlePx: 25 * look.u
        artistPx: 20 * look.u
    }
}
