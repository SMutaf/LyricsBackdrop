import QtQuick

import "screens.js" as Screens

// Strips cross the screen on fixed paths. They wipe one line off and leave the
// next, and while nobody sings they are the music itself. Words that come one by one
// are driven in along the same paths.
Item {
    id: root

    required property var s
    readonly property real lead: 0.2

    readonly property bool odd: root.s.k % 2 === 1

    // The two lines as pictures, each drawn once.
    component Page: Said {
        id: page

        property alias picture: source

        s: root.s
        visible: true
        opacity: 1

        Item {
            id: sheet

            anchors.fill: parent

            Words {
                x: 156
                y: root.height / 2
                text: root.s.capitals(page.text)
                pieces: page.capitals
                tone: page.tone
                face: "Oswald"
                weight: 700
                size: 268
                room: root.width - 320
                tall: root.height * 0.92
                most: 3
                lead: 1.13
                color: "white"
                onBlockChanged: source.scheduleUpdate()
            }
        }

        ShaderEffectSource {
            id: source

            sourceItem: sheet
            hideSource: true
            live: false
            visible: false
            mipmap: false
            textureSize: Qt.size(Math.ceil(root.width * root.s.pixel), Math.ceil(root.height * root.s.pixel))
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    ShaderEffect {
        anchors.fill: parent

        property var now: root.odd ? other.picture : even.picture
        property var was: root.odd ? even.picture : other.picture
        property color ground: root.s.options.background
        property color ink: root.s.options.lyrics
        property color strips: root.s.options.bars
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real grain: 1 / Math.max(0.01, root.s.pixel)
        property real age: root.s.k > 0 ? root.s.age : 9
        property real rest: root.s.rest
        property vector4d told: (root.odd ? other : even).told
        property vector4d late: (root.odd ? other : even).late
        property vector4d low: Qt.vector4d(root.s.bar(0), root.s.bar(1 / 9), root.s.bar(2 / 9), root.s.bar(3 / 9))
        property vector4d middle: Qt.vector4d(root.s.bar(4 / 9), root.s.bar(5 / 9), root.s.bar(6 / 9), root.s.bar(7 / 9))
        property real last: root.s.bar(8 / 9)

        fragmentShader: "qrc:/lw/view/screen_bars.frag.qsb"
    }
}
