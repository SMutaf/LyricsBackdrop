import QtQuick

// A soft shadow, laid behind something of the same size and a little lower.
Item {
    id: root

    property color tone: "black"
    property real soft: 40
    property real drop: 20
    property bool disc: false

    ShaderEffect {
        x: -root.soft * 2.2
        y: root.drop - root.soft * 2.2
        width: root.width + root.soft * 4.4
        height: root.height + root.soft * 4.4

        property color tone: root.tone
        property vector2d shape: Qt.vector2d(root.width, root.height)
        property vector2d room: Qt.vector2d(width, height)
        property real soft: root.soft
        property real disc: root.disc ? 1 : 0

        fragmentShader: "qrc:/lw/view/screen_drop.frag.qsb"
    }
}
