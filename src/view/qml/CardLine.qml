import QtQuick

// A line near the one being sung, for a card that has a place of its own for
// the one before it or the one after it: a jukebox's other strips, a
// newspaper's second column. Comes in softly when the song moves on, where
// movement is wanted.
Text {
    id: line

    property Item card

    // Which one: one after, minus one before.
    property int by: 1
    property bool capitals: false

    // How far it may be shrunk to stay whole.
    property real smallest: 0.7

    property int size: 20

    readonly property string words: line.card !== null ? line.card.lineBy(line.by) : ""

    text: line.capitals && line.card !== null ? line.card.capitals(line.words) : line.words
    textFormat: Text.PlainText
    elide: Text.ElideRight
    font.pixelSize: line.size
    fontSizeMode: Text.Fit
    minimumPixelSize: Math.max(6, Math.round(line.size * line.smallest))

    onWordsChanged: {
        if (line.card !== null && line.card.moves) {
            arrive.restart();
        }
    }
    property real come: 1
    NumberAnimation on come {
        id: arrive
        running: false
        from: 0
        to: 1
        duration: 420
        easing.type: Easing.OutCubic
    }
    property real strength: 1
    opacity: line.strength * line.come
}
