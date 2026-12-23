import QtQuick

// The cover filling its room, printed in two of its own colours in large dots.
Item {
    id: root

    property url source
    required property var tones
    property real pixel: 1

    readonly property int status: image.status
    readonly property bool there: image.status === Image.Ready

    // Once for each cover and size: the picture in a few pixels, about one to a dot,
    // and how its light and dark are shared out.
    function renew() {
        few.scheduleUpdate();
        shares.scheduleUpdate();
    }
    onThereChanged: root.renew()
    onWidthChanged: root.renew()
    onHeightChanged: root.renew()

    CoverPlain {
        anchors.fill: parent
        visible: !root.there
        tones: root.tones
    }

    Image {
        id: image

        anchors.fill: parent
        visible: false
        source: root.source
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: false
        mipmap: true
    }

    ShaderEffectSource {
        id: few

        sourceItem: image
        live: false
        visible: false
        smooth: true
        textureSize: Qt.size(Math.max(1, Math.ceil(root.width / 6)), Math.max(1, Math.ceil(root.height / 6)))
    }

    ShaderEffect {
        id: count

        width: 16
        height: 1
        visible: false
        blending: false

        property var source: few

        fragmentShader: "qrc:/lw/view/screen_levels.frag.qsb"
    }

    ShaderEffectSource {
        id: shares

        sourceItem: count
        live: false
        visible: false
        smooth: true
        textureSize: Qt.size(16, 1)
    }

    ShaderEffect {
        anchors.fill: parent
        visible: root.there

        property var source: few
        property var levels: shares
        property color paper: root.tones.light
        property color loud: root.tones.hot
        property color dark: root.tones.deep
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real pitch: 11
        property real grain: 1 / Math.max(0.01, root.pixel)

        fragmentShader: "qrc:/lw/view/screen_halftone.frag.qsb"
    }
}
