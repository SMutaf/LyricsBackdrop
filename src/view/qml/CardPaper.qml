import QtQuick

// The paper a card is printed on: see card_paper.frag.
ShaderEffect {
    // How many pixels one unit of the card's is.
    property real unit: 1
    property real seed: 1

    property color base: "#f6f2e8"
    property color edgeColour: "#785a32"
    property real clouds: 6
    property real grain: 5
    property real fibres: 0
    property real specks: 0
    property real edge: 0

    readonly property size size: Qt.size(width, height)

    fragmentShader: "qrc:/lw/view/card_paper.frag.qsb"
}
