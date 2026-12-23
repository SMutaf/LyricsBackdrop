import QtQuick

import "screens.js" as Screens

// An opened record sleeve: the cover on the left as it is, and on the right an
// empty page with the line on it, in the cover's own dark unless another is chosen.
Item {
    id: root

    required property var s

    readonly property var tones: root.s.tones
    readonly property real fold: Math.min(root.height, root.width * 0.58)

    Rectangle { anchors.fill: parent; color: root.s.options.background }

    Item {
        width: root.fold
        height: root.height
        clip: true

        Sleeve {
            anchors.centerIn: parent
            width: root.fold
            height: root.height
            source: root.s.art
            tones: root.tones
            pixel: root.s.pixel
        }
    }

    // The fold: the cover turns down into it and the page comes up out of it.
    Rectangle {
        x: root.fold - 70
        width: 160
        height: root.height
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#00000000" }
            GradientStop { position: 0.42; color: "#4d000000" }
            GradientStop { position: 0.45; color: "#24ffffff" }
            GradientStop { position: 0.5; color: "#42000000" }
            GradientStop { position: 1; color: "#00000000" }
        }
    }

    Repeater {
        model: 2

        delegate: Turn {
            id: turn

            s: root.s
            rests: true
            fade: Screens.clamp(turn.age / 0.3) * (1 - turn.leaving)

            Words {
                id: words

                ahead: turn.coming

                x: root.fold + 104
                y: root.height / 2 + 26 * (1 - Screens.out(turn.age / 0.45, 3))
                text: turn.text
                face: "Playfair Display"
                weight: 500
                size: 124
                room: root.width - root.fold - 104 - 66
                most: 4
                lead: 1.2
                color: root.s.options.lyrics
            }

            Text {
                x: root.fold + 106
                y: root.height / 2 + words.set.h / 2 + 24
                width: root.width - x - 66
                visible: turn.it.rest && root.s.title !== ""
                text: root.s.artist
                elide: Text.ElideRight
                color: root.s.options.artist
                font.family: "Playfair Display"
                font.weight: 500
                font.pixelSize: 44
                renderType: Text.CurveRendering
            }
        }
    }
}
