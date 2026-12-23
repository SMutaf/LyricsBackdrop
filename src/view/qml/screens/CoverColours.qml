import QtQuick

// A ground made of the cover's colours, with nothing of its drawing left.
Item {
    id: root

    property url source
    required property var tones
    property real pixel: 1

    // The page it goes over into on the right, how much of it there is there, and how
    // far across it is all there.
    property color page: "black"
    property real most: 0
    property real by: 1

    readonly property int status: image.status
    readonly property bool there: image.status === Image.Ready

    function renew() {
        few.scheduleUpdate();
        soft.renew();
    }
    onThereChanged: root.renew()
    onWidthChanged: root.renew()
    onHeightChanged: root.renew()

    Rectangle {
        anchors.fill: parent
        visible: !root.there
        gradient: Gradient {
            GradientStop { position: 0; color: root.tones.mid }
            GradientStop { position: 1; color: root.tones.deep }
        }
    }

    Image {
        id: image

        anchors.fill: parent
        visible: false
        source: root.source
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
        textureSize: Qt.size(8, 5)
    }

    Soft {
        id: soft

        width: root.width
        height: root.height
        source: few
        by: 170
        pixel: root.pixel
    }

    ShaderEffect {
        anchors.fill: parent
        visible: root.there

        property var source: soft.picture
        property color page: root.page
        property real most: root.most
        property real by: root.by
        property vector2d pixels: Qt.vector2d(root.width * root.pixel, root.height * root.pixel)

        fragmentShader: "qrc:/lw/view/screen_colours.frag.qsb"
    }
}
