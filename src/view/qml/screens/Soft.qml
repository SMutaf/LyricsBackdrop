import QtQuick

// A picture made softer: across and then down, once for each time the picture
// changes, and in as few pixels as say all there is of it.
Item {
    id: root

    property var source
    // How soft, in units of the stage. Nothing is made while it is nothing.
    property real by: 0
    // How many pixels of the screen a unit is.
    property real pixel: 1

    readonly property alias picture: second

    readonly property real share: Math.min(1, 4 / Math.max(0.1, root.by * root.pixel))
    readonly property size room: Qt.size(Math.max(1, Math.ceil(root.width * root.pixel * root.share)),
                                         Math.max(1, Math.ceil(root.height * root.pixel * root.share)))

    function renew() {
        first.scheduleUpdate();
        second.scheduleUpdate();
    }

    component Pass: ShaderEffect {
        width: root.width
        height: root.height
        visible: false
        blending: false

        property vector2d way
        property real by: Math.max(0.05, root.by * root.pixel * root.share)

        fragmentShader: "qrc:/lw/view/screen_soft.frag.qsb"
    }

    Pass {
        id: across
        property var source: root.source
        way: Qt.vector2d(1 / root.room.width, 0)
    }

    ShaderEffectSource {
        id: first
        sourceItem: across
        live: false
        visible: false
        textureSize: root.room
    }

    Pass {
        id: down
        property var source: first
        way: Qt.vector2d(0, 1 / root.room.height)
    }

    ShaderEffectSource {
        id: second
        sourceItem: down
        live: false
        visible: false
        textureSize: root.room
    }
}
