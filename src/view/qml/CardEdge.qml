import QtQuick

// The shade round a rounded box the size of this item: inside its edge, as in
// something sunk into the card, or outside it, under something lying on the
// card. See card_edge.frag.
Item {
    id: edge

    property real radius: 0
    property real blur: 6
    property real down: 0
    property real across: 0
    property color tone: Qt.rgba(0, 0, 0, 0.5)
    property bool outside: false

    ShaderEffect {
        readonly property real room: edge.outside ? Math.ceil(edge.blur + Math.abs(edge.down) + Math.abs(edge.across) + 1) : 0

        x: -room
        y: -room
        width: edge.width + room * 2
        height: edge.height + room * 2

        readonly property size size: Qt.size(width, height)
        readonly property size box: Qt.size(edge.width, edge.height)
        property real radius: edge.radius
        property real blur: edge.blur
        property vector2d drop: Qt.vector2d(edge.across, edge.down)
        property real outside: edge.outside ? 1 : 0
        property color tone: edge.tone

        fragmentShader: "qrc:/lw/view/card_edge.frag.qsb"
    }
}
