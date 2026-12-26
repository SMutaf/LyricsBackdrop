import QtQuick

import "screens.js" as Screens

// Paint sprayed on a wall through a stencil. It gets past the edges, and runs
// slowly down from the last row. In one go, or a word at a time as they are sung.
Item {
    id: root

    required property var s

    component Page: Plate {
        id: page

        readonly property var last: poster.rows.length > 0 ? poster.rows[poster.rows.length - 1] : null
        readonly property real foot: page.last !== null ? poster.y + page.last.y + page.last.h : root.height

        readonly property real seed: ((page.n % 9) + 9) % 9 + 1

        s: root.s
        softBy: 3
        wideBy: 30

        Poster {
            id: poster

            x: 110
            y: 80
            width: root.width - 220
            height: root.height - 300
            gap: 36
            stencil: true
            text: root.s.capitals(page.text)
            pieces: page.capitals
            tone: page.tone
            onRowsChanged: page.renew()
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    component Wall: Print {
        id: wall

        ShaderEffect {
            anchors.fill: parent
            blending: false

            property var soft: wall.page.soft
            property var wide: wall.page.wide
            property vector2d room: Qt.vector2d(root.width, root.height)
            property real seed: wall.page.seed

            fragmentShader: "qrc:/lw/view/screen_stencil.frag.qsb"
        }
    }

    Wall { id: evenWall; page: even }
    Wall { id: otherWall; page: other }

    readonly property var on: root.s.k % 2 ? other : even

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var painted: root.s.k % 2 ? otherWall.picture : evenWall.picture
        property var soft: root.on.soft
        property var wide: root.on.wide
        property vector4d told: root.on.told
        property color paint: root.s.options.lyrics
        property color wall: root.s.options.background
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real grain: 1 / Math.max(0.01, root.s.pixel)
        property real come: root.on.telling ? 2 : Screens.clamp(root.on.age / 0.34)
        property real age: root.on.age
        property real foot: root.on.foot
        property real seed: root.on.seed

        fragmentShader: "qrc:/lw/view/screen_spray.frag.qsb"
    }
}
