import QtQuick
import QtQuick.Effects

import "screens.js" as Screens

// One line on a white page with the time faint behind it. When it falls silent
// the ink goes to the time, and at night the page is black.
Item {
    id: root

    required property var s

    readonly property color paper: root.s.options.background
    readonly property color ink: root.s.options.lyrics
    readonly property color hand: root.s.options.clock
    // A colour needs a little more than black does to be told behind the line.
    readonly property real dark: Screens.mix(root.hand.hslSaturation > 0.2 ? 0.2 : 0.08, 1, root.s.rest)
    // Mixed rather than let through, so that where two shapes meet is no darker.
    readonly property color tint: Qt.tint(root.paper, Qt.alpha(root.hand, root.dark))

    Rectangle { anchors.fill: parent; color: root.paper }

    Item {
        id: clock

        anchors.centerIn: parent
        width: 1920
        height: 1080

        Repeater {
            model: 2

            delegate: Digits {
                required property int index

                x: index === 0 ? 60 : 1010
                y: 150
                width: 850
                height: 780
                text: index === 0 ? root.s.hourText : root.s.minuteText
                face: "Playfair Display"
                weight: 500
                color: root.tint
            }
        }

        Repeater {
            model: [400, 690]

            delegate: Rectangle {
                required property real modelData

                x: 960 - 34
                y: modelData - 34
                width: 68
                height: 68
                radius: 34
                color: root.tint
            }
        }
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            s: root.s

            readonly property real come: turn.telling ? 1 : Screens.smooth(0, 0.42, turn.age)
            // Out of focus as it comes, or as each of its words does, and as it goes.
            readonly property real soft: 26 * (1 - turn.come) + 20 * turn.leaving

            fade: Math.pow(turn.come, 0.7) * (1 - turn.leaving)

            layer.enabled: turn.visible && !turn.coming && turn.soft > 0.4
            layer.smooth: true
            layer.textureSize: Qt.size(Math.ceil(root.width * root.s.pixel), Math.ceil(root.height * root.s.pixel))
            layer.effect: MultiEffect {
                autoPaddingEnabled: false
                blurEnabled: true
                blurMax: 32
                blur: Math.min(1, turn.soft / 26)
            }

            Words {
                ahead: turn.coming
                x: root.width / 2
                y: root.height / 2 - 12
                centred: true
                text: turn.text
                pieces: turn.pieces
                since: turn.since
                haze: 26
                seen: u => Math.pow(Screens.smooth(0, 1, u), 0.7)
                face: "Playfair Display"
                weight: 500
                size: 176
                room: root.width - 420
                tall: root.height - 160
                most: 3
                lead: 1.2
                color: root.ink
            }
        }
    }
}
