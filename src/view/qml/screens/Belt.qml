import QtQuick

import "screens.js" as Screens

// The paper band round a Japanese record: pulled along by one line at a time in
// front of the cover.
Item {
    id: root

    required property var s

    readonly property var tones: root.s.tones
    readonly property real at: root.s.k - 1 + Screens.out(root.s.age / 0.6)
    readonly property real edge: root.height / 2 + 20
    readonly property real tall: 300

    Rectangle { anchors.fill: parent; color: root.s.options.background }

    Shade {
        anchors.fill: sleeve
        soft: 46
        drop: 26
        tone: Qt.alpha(root.s.options.shade, 0.6)
    }

    Sleeve {
        id: sleeve

        anchors.centerIn: parent
        width: Math.min(root.height * 0.87, root.width * 0.8)
        height: width

        source: root.s.art
        tones: root.tones
        pixel: root.s.pixel
    }

    // The band's own shade, above it a little and below it more.
    Rectangle {
        width: root.width
        height: 14
        y: root.edge - height
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.alpha(root.s.options.shade, 0) }
            GradientStop { position: 1; color: Qt.alpha(root.s.options.shade, 0.22) }
        }
    }
    Rectangle {
        width: root.width
        height: 34
        y: root.edge + root.tall
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.alpha(root.s.options.shade, 0.42) }
            GradientStop { position: 0.35; color: Qt.alpha(root.s.options.shade, 0.16) }
            GradientStop { position: 1; color: Qt.alpha(root.s.options.shade, 0) }
        }
    }

    Rectangle {
        y: root.edge
        width: root.width
        height: root.tall
        color: root.s.options.band
        clip: true

        Rectangle { y: 14; width: parent.width; height: 8; color: root.s.options.stripes }
        Rectangle { y: parent.height - 22; width: parent.width; height: 8; color: root.s.options.stripes }

        Repeater {
            model: 2

            delegate: Turn {
                id: turn

                s: root.s
                hold: 9
                rests: true
                height: root.tall
                x: (turn.n - root.at) * root.width
                visible: turn.n >= 0 && Math.abs(turn.n - root.at) <= 1
                opacity: 1

                Words {
                    ahead: turn.coming
                    x: root.width / 2
                    y: root.tall / 2 + 4
                    centred: true
                    text: root.s.capitals(turn.text)
                    face: "Oswald"
                    weight: 600
                    size: 168
                    room: root.width - 220
                    tall: 224
                    most: turn.text.length > 24 ? 2 : 1
                    lead: 1.16
                    color: turn.it.rest ? root.s.options.title : root.s.options.lyrics
                }

                // Where one length of the band is joined to the next.
                Rectangle {
                    x: root.width - 1.5
                    width: 3
                    height: root.tall
                    color: Qt.alpha(root.s.options.shade, 0.22)
                }
            }
        }
    }
}
