import QtQuick

import "screens.js" as Screens

// Straight lines on an empty sheet. A line of the song goes through them from the
// left: inside the letters they are thicker and half a step off. Or its words come up in
// them one by one, where it is known when each is sung.
Item {
    id: root

    required property var s

    component Page: Plate {
        id: page

        s: root.s
        hold: 0.2
        softBy: 2.5

        Words {
            x: root.width / 2
            y: root.height / 2 + set.size * 0.02
            centred: true
            text: root.s.capitals(page.text)
            pieces: page.capitals
            tone: page.tone
            face: "Archivo Black"
            weight: 400
            size: 290
            room: root.width - 220
            tall: root.height - 140
            most: 4
            lead: 1.24
            onBlockChanged: page.renew()
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    readonly property var on: root.s.k % 2 ? other : even

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var words: root.on.soft
        property color ground: "#ffffff"
        property color ink: "#0e0e11"
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real grain: 1 / Math.max(0.01, root.s.pixel)
        property real come: root.on.telling ? 2 : Screens.inOut(root.on.age / 0.8)
        property vector4d told: root.on.told
        property real gone: Screens.inOut(root.on.leaving)

        fragmentShader: "qrc:/lw/view/screen_stripes.frag.qsb"
    }
}
