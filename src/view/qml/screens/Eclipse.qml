import QtQuick

import "screens.js" as Screens

// Black letters in front of a black wall. The light behind them shows only their
// edges, and goes slowly from one side to the other while the line is up. Or all of
// it the other way round: white letters on a white wall, and a black light. It is lit
// behind each word as that is sung, where that is known.
Item {
    id: root

    required property var s

    component Page: Plate {
        id: page

        s: root.s
        hold: 0.2
        softBy: 9
        wideBy: 46

        Words {
            x: root.width / 2
            y: root.height / 2
            centred: true
            text: page.text
            pieces: page.pieces
            tone: page.tone
            face: root.s.plainFace
            weight: 700
            size: 280
            room: root.width - 360
            tall: root.height - 260
            most: 4
            lead: 1.12
            tight: -0.022
            onBlockChanged: page.renew()
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    readonly property var on: root.s.k % 2 ? other : even

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var words: root.on.picture
        property var soft: root.on.soft
        property var wide: root.on.wide
        property color light: root.s.options.white ? root.s.options.whiteLight : root.s.options.light
        property real white: root.s.options.white ? 1 : 0
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real grain: 1 / Math.max(0.01, root.s.pixel)
        property real lit: (root.on.telling ? 1 : Screens.out(root.on.age / 0.9, 3)) * (1 - Screens.inOut(root.on.leaving))
        property vector4d told: root.on.told
        property vector2d away: Qt.vector2d((root.s.k % 2 ? 1 : -1) * (9 - 2.4 * Math.min(root.on.age, 7.5)),
                                            -7 + 1.2 * root.on.age)

        fragmentShader: "qrc:/lw/view/screen_eclipse.frag.qsb"
    }
}
