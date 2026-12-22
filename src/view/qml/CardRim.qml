import QtQuick

// The hairline of light on the edge of something solid, brightest where it
// faces the light, above on the left. Laid over what it is the edge of.
ShaderEffect {
    property size size: Qt.size(width, height)
    property real radius: 0
    property real base: 0.08
    property real facing: 0.36

    fragmentShader: "qrc:/lw/view/card_rim.frag.qsb"
}
