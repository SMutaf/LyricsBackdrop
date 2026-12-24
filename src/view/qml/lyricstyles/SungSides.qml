import QtQuick

// A stage whose picture runs off it to either side, and fades there instead
// of being cut: a rope.
Item {
    id: root

    required property var sung

    // How far in from the side everything is there, in the stage's units.
    property real fade: 46

    default property alias content: whole.data

    // And how much of that shows nothing at all.
    readonly property real gone: 8

    anchors.fill: parent

    layer.enabled: root.sung.shaders
    layer.smooth: true
    layer.textureSize: Qt.size(Math.ceil(root.width * root.sung.finely), Math.ceil(root.height * root.sung.finely))
    layer.effect: ShaderEffect {
        property var source
        property real from: root.gone / width
        property real to: root.fade / width
        fragmentShader: "qrc:/lw/view/word_sides.frag.qsb"
    }

    Item {
        x: root.gone
        width: parent.width - root.gone * 2
        height: parent.height
        clip: true

        Item {
            id: whole

            x: -root.gone
            width: root.width
            height: root.height
        }
    }
}
