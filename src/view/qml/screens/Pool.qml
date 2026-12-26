import QtQuick

import "screens.js" as Screens

// The line lies on the bottom of a pool. With each one a drop falls, and as its
// ring widens the old line goes with it and the new one stays. Where it is known when
// each word is sung a small one falls on it and leaves it there.
Item {
    id: root

    required property var s
    readonly property real lead: 0.16

    component Page: Plate {
        id: page

        s: root.s

        // The drop on the word that is sung at that share of the line and came so long ago.
        function drop(share, ago) {
            const word = ago > 2 ? undefined : lines.places.find(at => Math.abs(at.s - share * page.span) < 0.01);
            return word === undefined ? Qt.vector3d(0, 0, 9)
                : Qt.vector3d(lines.x + word.x + word.w / 2, lines.y + word.y - lines.set.size * 0.33, ago);
        }

        Words {
            id: lines

            x: root.width / 2
            y: root.height / 2
            centred: true
            text: page.text
            pieces: page.pieces
            tone: page.tone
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
        property vector4d told: root.on.told
        property vector3d one: root.on.drop(root.on.late.x, root.on.late.y)
        property vector3d two: root.on.drop(root.on.late.z, root.on.late.w)

        fragmentShader: "qrc:/lw/view/screen_pool.frag.qsb"
    }
}
