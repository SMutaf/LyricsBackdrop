import QtQuick

// The cover printed in one ink: as a photograph with only its light and dark
// left, in dots or in cut lines. See card_print.frag.
Item {
    id: printed

    property url art
    property color colour: "#6a5acd"
    property real unit: 1
    property real fine: 1

    // Which part of the cover, as shares of it: where it starts, across and
    // down, and how wide. Its height follows from the print's own shape.
    property real cropX: 0
    property real cropY: 0
    property real cropWide: 1

    // "photo", "dots" or "lines".
    property string way: "photo"
    property real pitch: 3.6
    property real hard: 1.15
    property real middle: 0.45
    property real grain: 0
    property real push: 0
    property color ink: "#1a1814"
    property color paper: "transparent"
    // How round its corners are.
    property real round: 0
    // Torn out of something: how far its edges wander.
    property real torn: 0

    Item {
        id: picture

        anchors.fill: parent
        visible: false
        clip: true

        CardCover {
            readonly property real side: printed.width / printed.cropWide

            x: -printed.cropX * side
            y: -printed.cropY * side
            width: side
            height: side
            art: printed.art
            colour: printed.colour
            detail: printed.fine
        }
    }

    ShaderEffect {
        anchors.fill: parent

        property var source: ShaderEffectSource {
            sourceItem: picture
            hideSource: false
            live: true
            smooth: true
            textureSize: Qt.size(Math.max(1, Math.ceil(printed.width * Screen.devicePixelRatio * printed.fine)),
                                 Math.max(1, Math.ceil(printed.height * Screen.devicePixelRatio * printed.fine)))
        }
        readonly property size size: Qt.size(width, height)
        property real unit: printed.unit
        property real kind: printed.way === "dots" ? 1 : printed.way === "lines" ? 2 : 0
        property real pitch: printed.pitch
        property real hard: printed.hard
        property real middle: printed.middle
        property real grain: printed.grain
        property real push: printed.push
        property real round_: printed.round
        property real torn: printed.torn
        property color ink: printed.ink
        property color paper: printed.paper

        fragmentShader: "qrc:/lw/view/card_print.frag.qsb"
    }
}
