import QtQuick

import "card_specs.js" as Specs

// What is playing, on the cards that write it the plain way: the song over
// its singer, in the system's own display type.
Column {
    id: song

    property Item card
    property real titlePx: 24
    property real artistPx: 19
    property color colour: "#ffffff"
    property real quiet: 0.86

    spacing: Math.round(song.artistPx * 0.08)

    Text {
        width: parent.width
        text: song.card !== null ? song.card.title : ""
        color: song.colour
        elide: Text.ElideRight
        font.family: Specs.face
        font.weight: 650
        font.variableAxes: ({ "opsz": 36 })
        font.pixelSize: Math.max(8, Math.round(song.titlePx))
    }
    Text {
        width: parent.width
        text: song.card !== null ? song.card.artist : ""
        color: song.colour
        opacity: song.quiet
        elide: Text.ElideRight
        font.family: Specs.face
        font.pixelSize: Math.max(8, Math.round(song.artistPx))
    }
}
