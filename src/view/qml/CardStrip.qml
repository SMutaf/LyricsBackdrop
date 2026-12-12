import QtQuick
import QtQuick.Effects

import "card_specs.js" as Specs

// A strip from a photo booth, two inches by six, a little crooked.
//
// Three frames down it, as if the booth had taken the cover three times and
// it had moved between them: each framed a little closer, and each printed
// differently -- in colour, in black and white, warm and faded. Under them,
// where the strip is left white, the words are written by hand, and the
// booth has stamped the date in red.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"

    property date now: new Date()

    Rectangle {
        anchors.fill: parent
        color: "#fbfaf6"
    }

    Repeater {
        // How close each frame is, where it looks, and how it is printed.
        model: [
            { zoom: 1.0, dx: 0.0, dy: 0.0, saturation: 0.05, contrast: 0.08, warm: 0.0 },
            { zoom: 1.35, dx: -0.1, dy: -0.08, saturation: -1.0, contrast: 0.22, warm: 0.0 },
            { zoom: 1.7, dx: 0.12, dy: 0.06, saturation: -0.45, contrast: 0.05, warm: 0.35 }
        ]

        Item {
            id: frame

            required property var modelData
            required property int index

            x: look.w * 0.08
            y: look.w * (0.08 + index * 0.665)
            width: look.w * 0.84
            height: look.w * 0.62
            clip: true

            CardCover {
                id: photo

                width: frame.width * frame.modelData.zoom
                height: width
                x: (frame.width - width) / 2 + frame.modelData.dx * width
                y: (frame.height - height) / 2 + frame.modelData.dy * width
                visible: false

                art: look.card !== null ? look.card.artwork : ""
                colour: look.base
            }

            MultiEffect {
                anchors.fill: photo
                source: photo
                saturation: frame.modelData.saturation
                contrast: frame.modelData.contrast
                colorization: frame.modelData.warm
                colorizationColor: "#c98a4a"
            }

            // The flash falls off towards the frame's edges.
            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.12) }
                    GradientStop { position: 0.3; color: "transparent" }
                    GradientStop { position: 0.75; color: "transparent" }
                    GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.16) }
                }
            }
        }
    }

    // The booth's stamp.
    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: look.h - look.w * 0.2
        rotation: -3
        text: Qt.formatDate(look.now, "dd.MM.yyyy")
        color: "#b8322a"
        opacity: 0.78
        font.family: "Consolas"
        font.bold: true
        font.pixelSize: Math.round(look.w * 0.07)
        font.letterSpacing: look.w * 0.01
    }
}
