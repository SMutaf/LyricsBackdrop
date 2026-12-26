import QtQuick

import lw.view

// What is put in here is printed: its edges a little uneven and a speck
// missing here and there. See card_ink.frag.
Item {
    id: ink

    default property alias set: plate.data

    property real unit: 1
    property real fine: 1
    property real spread: 0.9
    property real wear: 1
    property real press: 0

    Item {
        id: plate

        anchors.fill: parent
        visible: false
    }

    ShaderEffect {
        anchors.fill: parent

        property var source: ShaderEffectSource {
            sourceItem: plate
            hideSource: false
            live: true
            smooth: true
            textureSize: Qt.size(Math.max(1, Math.ceil(ink.width * Pixels.ratio * ink.fine)),
                                 Math.max(1, Math.ceil(ink.height * Pixels.ratio * ink.fine)))
        }
        readonly property size size: Qt.size(width, height)
        property real unit: ink.unit
        property real spread: ink.spread
        property real wear: ink.wear
        property real press: ink.press

        fragmentShader: "qrc:/lw/view/card_ink.frag.qsb"
    }
}
