import QtQuick

import "screens.js" as Screens

// The kind of clock that has stood on desks for fifty years, telling the time and
// nothing else.
Item {
    id: root

    required property var s

    readonly property color ink: "#1c1e1d"
    readonly property color sun: "#f0b400"
    readonly property real radius: 420

    Rectangle { anchors.fill: parent; color: "#d3d9d6" }

    Item {
        id: dial

        x: Screens.mix(520, root.width / 2, root.s.rest)
        y: root.height / 2

        Shade {
            x: -root.radius
            y: -root.radius
            width: root.radius * 2
            height: width
            disc: true
            soft: 58
            drop: 34
            tone: "#5928342f"
        }

        ShaderEffect {
            x: -root.radius - 4
            y: x
            width: root.radius * 2 + 8
            height: width

            property color face: "#f6f8f6"
            property color ink: root.ink
            property color faint: "#8b938f"
            property real radius: root.radius
            property real grain: 1 / Math.max(0.01, root.s.pixel)

            fragmentShader: "qrc:/lw/view/screen_dial.frag.qsb"
        }

        component Hand: Rectangle {
            property real reach: 100
            property real tail: 48
            property real turn: 0

            x: -width / 2
            y: -reach
            height: reach + tail
            antialiasing: true
            transform: Rotation { origin.x: width / 2; origin.y: reach; angle: 360 * turn }
        }

        readonly property real minute: root.s.minute + root.s.second / 60

        Hand { width: 26; reach: 216; color: root.ink; turn: ((root.s.hour % 12) + dial.minute / 60) / 12 }
        Hand { width: 17; reach: 330; color: root.ink; turn: dial.minute / 60 }
        Hand { width: 6; reach: 352; tail: 84; color: root.sun; turn: root.s.second / 60 }

        Rectangle { x: -19; y: -19; width: 38; height: 38; radius: 19; color: root.sun }
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            s: root.s
            hold: 0.22

            readonly property real up: Screens.inOut(turn.leaving)

            Words {
                ahead: turn.coming
                x: 1048
                y: root.height / 2
                text: turn.text
                pieces: turn.pieces
                since: turn.since
                face: root.s.plainFace
                weight: 600
                tight: -0.022
                size: 132
                room: root.width - 1048 - 62
                most: 5
                color: root.ink
                // Each row, or each word as it is sung, rises into its own place and out over
                // the top of it.
                cut: turn.coming || turn.age < 1.2 || turn.up > 0 || turn.telling
                drop: (i, lead) => (turn.timed ? 0 : (1 - Screens.out((turn.age - i * 0.05) / 0.42)) * lead * 1.25) - turn.up * lead * 1.25
                sink: (u, lead) => (1 - Screens.out(u)) * lead * 1.25
            }
        }
    }
}
