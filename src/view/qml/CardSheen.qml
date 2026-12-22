import QtQuick

// Light or shade laid over something at an angle, or outwards from a point,
// through up to four colours. See card_sheen.frag.
ShaderEffect {
    id: sheen

    // Which way it runs, in degrees from straight up, clockwise.
    property real degrees: 180
    // Outwards from the middle instead, that point and how far as shares.
    property bool outwards: false
    property point middle: Qt.point(0.5, 0.5)
    property size reach: Qt.size(0.5, 0.5)

    property color c0: "transparent"
    property color c1: "transparent"
    property color c2: sheen.c1
    property color c3: sheen.c2
    property vector4d stops: Qt.vector4d(0, 1, 1, 1)

    readonly property size size: Qt.size(width, height)
    readonly property real angle: sheen.degrees * Math.PI / 180
    readonly property real round_: sheen.outwards ? 1 : 0

    fragmentShader: "qrc:/lw/view/card_sheen.frag.qsb"
}
