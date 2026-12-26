import QtQuick

import "screens.js" as Screens

// Written in vapour on an empty sky. It softens while it stands, and the wind
// takes it when the next one comes. A word at a time where it is known when each is sung.
Item {
    id: root

    required property var s
    readonly property real lead: 0.14

    component Page: Plate {
        id: page

        // How far the wind has it. It has let go of it before the next line is
        // made in its place.
        readonly property real blown: page.coming || !page.there
                                      ? 1 : Screens.clamp(root.s.t - page.it.end + 0.35)

        s: root.s
        softBy: 6
        wideBy: 22

        Words {
            x: root.width / 2
            y: root.height / 2 + set.size * 0.02
            centred: true
            text: root.s.capitals(page.text)
            pieces: page.capitals
            tone: page.tone
            face: root.s.plainFace
            weight: 700
            size: 240
            room: root.width - 420
            tall: root.height - 240
            most: 4
            lead: 1.24
            tight: 0.035
            onBlockChanged: page.renew()
        }
    }

    Page { id: even; index: 0 }
    Page { id: other; index: 1 }

    readonly property var on: root.s.k % 2 ? other : even
    readonly property var off: root.s.k % 2 ? even : other

    ShaderEffect {
        id: cloud

        width: 512
        height: 512
        visible: false
        blending: false
        fragmentShader: "qrc:/lw/view/screen_cloud.frag.qsb"
    }

    ShaderEffectSource {
        id: tile

        sourceItem: cloud
        live: false
        visible: false
        mipmap: true
        smooth: true
        wrapMode: ShaderEffectSource.Repeat
        textureSize: Qt.size(512, 512)
    }

    // Nothing in it has an edge, so half the pixels say all there is of it at a
    // quarter of the cost.
    ShaderEffect {
        anchors.fill: parent
        blending: false
        layer.enabled: true
        layer.smooth: true
        layer.textureSize: Qt.size(Math.ceil(root.width * root.s.pixel / 2), Math.ceil(root.height * root.s.pixel / 2))

        property var now: root.on.soft
        property var nowWide: root.on.wide
        property var was: root.off.soft
        property var wasWide: root.off.wide
        property var clouds: tile
        property color high: root.s.options.background
        property color low: root.s.options.low
        property color ink: root.s.options.lyrics
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real time: root.s.t
        property real come: root.on.telling ? 2 : Screens.inOut(root.on.age)
        property vector4d told: root.on.told
        property real old: Screens.clamp(root.on.age / 8)
        property real gone: root.on.blown
        property real wasGone: root.off.blown

        fragmentShader: "qrc:/lw/view/screen_sky.frag.qsb"
    }
}
