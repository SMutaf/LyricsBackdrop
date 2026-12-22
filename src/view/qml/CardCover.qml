import QtQuick
import QtQuick.Effects

// The album art on a card: the picture, cropped to fill, or a stand-in in
// the cover's colour when there is no picture yet. Square-cornered, rounded
// or round.
//
// Its own file, with what it draws handed to it, so that every card that
// shows the cover shows the same one.
Item {
    id: cover

    // The picture, and the colour to stand in with.
    property url art
    property color colour: "#6a5acd"

    // Corner radius; half the side makes it round.
    property real radius: 0

    // How many times finer than the screen to decode the picture: one for
    // a card that stands straight, which is drawn one pixel to one; two for
    // one that is turned, which is drawn at twice the size and smoothed
    // down, and would otherwise blow the picture up only to shrink it.
    property real detail: 1

    // How far down the stand-in's note is, for a card with its words over the
    // middle of the cover.
    property real noteAt: 0.5

    readonly property bool hasArt: cover.art.toString() !== ""

    Item {
        id: picture

        anchors.fill: parent
        visible: cover.radius <= 0
        layer.enabled: cover.radius > 0
        layer.smooth: true
        layer.textureSize: Qt.size(Math.max(1, Math.ceil(cover.width * Screen.devicePixelRatio * cover.detail)),
                                   Math.max(1, Math.ceil(cover.height * Screen.devicePixelRatio * cover.detail)))

        Rectangle {
            anchors.fill: parent
            visible: !cover.hasArt || image.status !== Image.Ready

            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.lighter(cover.colour, 1.2) }
                GradientStop { position: 1.0; color: Qt.darker(cover.colour, 2.2) }
            }

            Text {
                anchors.centerIn: parent
                anchors.verticalCenterOffset: (cover.noteAt - 0.5) * parent.height
                text: "♪"
                color: Qt.rgba(1, 1, 1, 0.5)
                font.pixelSize: Math.max(6, Math.round(parent.height * 0.4))
            }
        }

        Image {
            id: image

            anchors.fill: parent
            source: cover.art
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            smooth: true
            // Decoded at exactly the size it is drawn at on this screen, one
            // pixel of the picture to one of the screen. Any larger and it
            // has to be shrunk again as it is drawn, which softens it; the
            // album art in a card is small, and every pixel of it shows.
            sourceSize.width: Math.max(1, Math.round(cover.width * Screen.devicePixelRatio * cover.detail))
            sourceSize.height: Math.max(1, Math.round(cover.height * Screen.devicePixelRatio * cover.detail))
        }
    }

    Rectangle {
        id: shape

        anchors.fill: parent
        radius: cover.radius
        visible: false
        layer.enabled: true
        layer.smooth: true
        layer.textureSize: Qt.size(Math.max(1, Math.ceil(cover.width * Screen.devicePixelRatio * cover.detail)),
                                   Math.max(1, Math.ceil(cover.height * Screen.devicePixelRatio * cover.detail)))
    }

    MultiEffect {
        anchors.fill: parent
        visible: cover.radius > 0

        source: picture
        maskEnabled: true
        maskSource: shape
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1.0
    }
}
