import QtQuick

// A line of type on a card, measured in the card's own units: how far down
// its line starts, how tall that line is, the size of the letters in it and
// how far they are set apart. Too long for its room it is set a little
// smaller, and only then cut short.
Text {
    id: type

    property real u: 1
    property real down: 0
    property real tall: type.size * 1.3
    property real size: 20
    property real spaced: 0
    property real smallest: 0.65

    y: Math.round(type.down * type.u)
    height: Math.round(type.tall * type.u)
    verticalAlignment: Text.AlignVCenter
    textFormat: Text.PlainText
    elide: Text.ElideRight
    fontSizeMode: Text.HorizontalFit
    minimumPixelSize: Math.max(5, Math.round(type.size * type.u * type.smallest))
    font.pixelSize: Math.max(5, Math.round(type.size * type.u))
    font.letterSpacing: type.spaced * type.size * type.u
}
