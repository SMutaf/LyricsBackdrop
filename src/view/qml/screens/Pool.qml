import QtQuick

import "screens.js" as Screens

// The line lies on the bottom of a pool. With each one a drop falls, and as its
// ring widens the old line goes with it and the new one stays.
Item {
    id: root

    required property var s
    readonly property real lead: 0.16

    component Page: Plate {
        id: page

        s: root.s

        Words {
            x: root.width / 2
            y: root.height / 2
            centred: true
            text: page.text
            face: root.s.plainFace
            weight: 700
            size: 250
            room: Math.min(1560, root.width - 360)
            tall: Math.min(800, root.height - 280)
            most: 4
            lead: 1.12
            tight: -0.022
            onBlockChanged: page.renew()
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    readonly property var on: root.s.k % 2 ? other : even
    readonly property var off: root.s.k % 2 ? even : other

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var now: root.on.picture
        property var was: root.off.picture
        property vector2d room: Qt.vector2d(root.width, root.height)
        property vector2d drop: Qt.vector2d(root.width / 2 - 400 + 800 * Screens.hash(root.s.k * 3.7),
                                            root.height / 2 - 210 + 420 * Screens.hash(root.s.k * 5.1))
        property real grain: 1 / Math.max(0.01, root.s.pixel)
        // Past every letter by the time the next line is made in the old one's place.
        property real front: 1600 * root.on.age + 300 * root.on.age * root.on.age
        property real force: root.on.age < 9 ? Math.exp(-1.5 * root.on.age) : 0
        property real time: root.s.t

        fragmentShader: "qrc:/lw/view/screen_pool.frag.qsb"
    }
}
