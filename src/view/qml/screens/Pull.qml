import QtQuick

import "screens.js" as Screens

// Letters drawn out to the upper and the lower edge like threads. A new line's
// are pulled tight, or each word's as it is sung; the old one's let go.
Item {
    id: root

    required property var s
    readonly property real lead: 0.12

    component Page: Plate {
        id: page

        readonly property real tall: lines.set.size * 0.81
        readonly property real first: lines.y + Screens.baseOf(lines.set, 0, 0)
        readonly property real last: lines.y + Screens.baseOf(lines.set, 0, lines.set.rows.length - 1)

        s: root.s
        hold: 0.2

        Words {
            id: lines

            x: root.width / 2
            y: root.height / 2 + set.size * 0.06
            centred: true
            text: root.s.capitals(page.text)
            pieces: page.capitals
            tone: page.tone
            face: "Oswald"
            weight: 700
            size: 290
            room: root.width - 280
            tall: root.height - 320
            most: 3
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

        property var words: root.on.picture
        property color ground: root.s.options.background
        property color ink: root.s.options.lyrics
        property color thread: root.s.options.threads
        property vector2d room: Qt.vector2d(root.width, root.height)
        // Taken from where the letters are at their fullest, not from their feet.
        property real up: root.on.first - root.on.tall * 0.74
        property real low: root.on.last - root.on.tall * 0.26
        property real far: (root.on.telling ? 1 : Screens.out(root.on.age / 0.7)) * (1 - Screens.inOut(root.on.leaving))
        property vector4d told: root.on.told
        property real shown: (root.on.telling ? 1 : Screens.clamp(root.on.age / 0.1)) * (1 - Screens.clamp(root.on.leaving * 1.6 - 0.6))

        fragmentShader: "qrc:/lw/view/screen_pull.frag.qsb"
    }
}
