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

    readonly property bool hasArt: cover.art.toString() !== ""

    Item {
        id: picture

        anchors.fill: parent
        visible: cover.radius <= 0
        layer.enabled: cover.radius > 0
        layer.smooth: true

        Rectangle {
            anchors.fill: parent
            visible: !cover.hasArt || image.status !== Image.Ready

            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.lighter(cover.colour, 1.2) }
                GradientStop { position: 1.0; color: Qt.darker(cover.colour, 2.2) }
            }

            Text {
                anchors.centerIn: parent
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
            sourceSize.width: Math.max(1, Math.round(cover.width * Screen.devicePixelRatio))
            sourceSize.height: Math.max(1, Math.round(cover.height * Screen.devicePixelRatio))
        }
    }

    Rectangle {
        id: shape

        anchors.fill: parent
        radius: cover.radius
        visible: false
        layer.enabled: true
        layer.smooth: true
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
