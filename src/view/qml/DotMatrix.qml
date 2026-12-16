import QtQuick

// What an item looks like shown on a board of lamps: set as its layer's
// effect, and everything drawn in it is lit on a grid of round dots, with
// unlit ones everywhere else. Used by the LED card for its own panel and by
// the view for the words written on it, at the same pitch, so that the two
// share one board.
ShaderEffect {
    // Filled in by the layer.
    property var source

    property real pitch: 6
    property color off: Qt.rgba(1.0, 0.69, 0.24, 0.07)

    // A part of the item to leave dark, for lamps drawn by something else.
    property rect hole: Qt.rect(0, 0, 0, 0)

    // What is behind it on the desktop, and where it is in that picture,
    // for lit lamps to stand out from: against at 0, it is not looked at.
    property real against: 0
    property var behind: source
    property rect within: Qt.rect(0, 0, 1, 1)

    readonly property size size: Qt.size(width, height)

    fragmentShader: "qrc:/lw/view/dot_matrix.frag.qsb"
}
