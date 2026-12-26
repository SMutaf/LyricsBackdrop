import QtQuick

import "screens.js" as Screens

// White letters on a white wall: only their shadow can be read. The sun is low
// on one side for one line and on the other for the next, and climbs while the
// line is up. Where it is known when each word is sung its shadow grows out of it then.
Item {
    id: root

    required property var s

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#eff2f4" }
            GradientStop { position: 1; color: "#e4e9ed" }
        }
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            s: root.s
            rests: true

            readonly property real here: (turn.telling ? 1 : Screens.out(turn.age / 0.55, 3)) * (1 - Screens.inOut(turn.leaving))
            readonly property real lean: (64 - 5 * Math.min(turn.age, 7)) * Screens.TAU / 360
            readonly property real across: (turn.n % 2 ? 1 : -1) * Math.sin(turn.lean)
            readonly property real down: Math.cos(turn.lean)
            readonly property real reach: words.set.size * 0.62 * turn.here * (1 + 0.05 * root.s.kick)

            visible: turn.text !== "" && (turn.coming || turn.here > 0.02)

            Item {
                id: sheet

                anchors.fill: parent
                visible: false

                Words {
                    id: words

                    x: root.width / 2
                    y: root.height / 2 - 40
                    centred: true
                    text: root.s.capitals(turn.text)
                    pieces: turn.capitals
                    tone: turn.tone
                    face: "Archivo Black"
                    weight: 400
                    size: 226
                    room: root.width - 300
                    tall: root.height - 200
                    most: 4
                    lead: 1.2
                    onBlockChanged: letters.scheduleUpdate()
                }
            }

            ShaderEffectSource {
                id: letters

                sourceItem: sheet
                live: false
                visible: false
                textureSize: Qt.size(Math.ceil(root.width * root.s.pixel), Math.ceil(root.height * root.s.pixel))
            }

            // The shadow is soft, so half the pixels say all there is of it and
            // it costs a quarter.
            ShaderEffect {
                id: shade

                x: -turn.across * 60
                width: root.width
                height: root.height
                layer.enabled: true
                layer.smooth: true
                layer.textureSize: Qt.size(Math.ceil(root.width * root.s.pixel / 2), Math.ceil(root.height * root.s.pixel / 2))

                property var words: letters
                property vector4d told: turn.told
                property vector2d way: Qt.vector2d(turn.across * turn.reach / root.width, turn.down * turn.reach / root.height)
                property color close: "#64768f"
                property color away: "#e2e7ec"

                fragmentShader: "qrc:/lw/view/screen_shadow.frag.qsb"
            }

            ShaderEffect {
                x: shade.x
                width: root.width
                height: root.height

                property var words: letters
                property vector4d told: turn.told
                property color ink: "#eaeef1"

                fragmentShader: "qrc:/lw/view/screen_words.frag.qsb"
            }
        }
    }
}
