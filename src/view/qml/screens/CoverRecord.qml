import QtQuick

// A record with the cover for its label, going round while the song plays.
Item {
    id: root

    property url source
    required property var tones
    property real pixel: 1
    // How far out the label reaches.
    property real label: 150
    // Seconds into the song, which is what turns it.
    property real at: 0

    readonly property int status: image.status

    Image {
        id: image

        visible: false
        source: root.source
        asynchronous: true
        cache: false
        mipmap: true
    }

    ShaderEffect {
        anchors.fill: parent

        property var cover: image
        property color shine: root.tones.pale
        property color plain: root.tones.hot
        property vector2d shape: image.status === Image.Ready ? Qt.vector2d(image.implicitWidth, image.implicitHeight)
                                                              : Qt.vector2d(0, 0)
        property real radius: root.width / 2
        property real label: root.label
        property real grain: 1 / Math.max(0.01, root.pixel)
        // Slower than a real one: a turn in nine seconds.
        property real turn: (root.at / 9 - Math.floor(root.at / 9)) * 2 * Math.PI

        fragmentShader: "qrc:/lw/view/screen_record.frag.qsb"
    }
}
