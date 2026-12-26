import QtQuick

import "screens.js" as Screens

// A line behind ribbed glass: in strips while it is far off, and to be read once
// it is against it. One patch of colour wanders about behind. The words are brought up
// to it one by one where it is known when each is sung.
Item {
    id: root

    required property var s
    readonly property real lead: 0.16

    component Page: Plate {
        id: page

        s: root.s
        hold: 0.24
        distant: true

        Words {
            x: root.width / 2
            y: root.height / 2
            centred: true
            text: page.text
            pieces: page.pieces
            tone: page.tone
            face: root.s.plainFace
            weight: 700
            size: 260
            room: root.width - 340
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
        property color ground: root.s.options.background
        property color ink: root.s.options.lyrics
        property color glow: root.s.options.light
        property vector2d room: Qt.vector2d(root.width, root.height)
        property vector2d patchAt: Qt.vector2d(root.width / 2 + 520 * Math.sin(root.s.t * 0.11 + 1),
                                               root.height / 2 + 20 + 170 * Math.sin(root.s.t * 0.17))
        property real deep: Math.max(root.on.telling ? 0 : 1 - Screens.out(root.on.age / 0.75, 3), Screens.inOut(root.on.leaving))
        property vector4d told: root.on.told
        property vector4d late: root.on.late
        property real shown: (root.on.telling ? 1 : Screens.clamp(root.on.age / 0.14)) * (1 - Screens.smooth(0.6, 1, root.on.leaving))

        fragmentShader: "qrc:/lw/view/screen_reed.frag.qsb"
    }
}
