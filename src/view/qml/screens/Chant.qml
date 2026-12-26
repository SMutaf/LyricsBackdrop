import QtQuick

import "screens.js" as Screens

// The same line in every row, as a crowd shouts it back. One of them is filled in,
// and steps down with the drum. A word at a time where it is known when each is sung.
Item {
    id: root

    required property var s

    // How often the drum has been heard. A step is a rise in it, and there are
    // never as many as three in a second: that much red coming and going is a
    // danger to some people.
    property int steps: 0
    property real least: 0
    property real steppedAt: -9

    Connections {
        target: root.s
        function onKickChanged() {
            const kick = root.s.kick;
            root.least = Math.min(root.least, kick);
            if (kick - root.least > 0.22 && Math.abs(root.s.t - root.steppedAt) > 0.34) {
                root.steppedAt = root.s.t;
                root.least = kick;
                ++root.steps;
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: root.s.options.background
    }

    FontMetrics {
        id: rule
        font.family: "Oswald"
        font.weight: 700
        font.pixelSize: 200
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            objectName: "chantTurn"

            readonly property var chant: turn.text === "" || rule.font.pixelSize !== 200 || root.width < 200
                ? ({ rows: [], times: 0 })
                : Screens.chantOf(rule, turn.timed ? turn.capitals : root.s.capitals(turn.text), root.width - 80, root.height)
            readonly property int per: turn.chant.rows.length
            readonly property int count: turn.per * turn.chant.times
            readonly property real tall: root.height / Math.max(1, turn.count)

            readonly property bool turned: root.s.options.swap && turn.n % 2 === 1
            readonly property color ground: turn.turned ? root.s.options.lyrics : root.s.options.background
            readonly property color ink: turn.turned ? root.s.options.background : root.s.options.lyrics

            // As the line comes, and with each word of it.
            readonly property real struck: Math.min(turn.age, turn.telling ? turn.late.y : 9)
            readonly property real shake: turn.struck < 1 && !turn.coming ? Math.exp(-turn.struck * 13) : 0

            // How far off to the side row i still is.
            function off(i) {
                const u = turn.coming ? 1 : Screens.clamp((turn.age - 0.012 * i) / 0.08);
                return u >= 1 ? 0 : (1 - u * u) * root.width * (i % 2 ? 1 : -1) - (u <= 0 ? 9e3 * (i % 2 ? -1 : 1) : 0);
            }

            component Shout: Item {
                id: shout

                property int at: 0
                property bool filled: false
                readonly property var said: turn.per > 0 ? turn.chant.rows[shout.at % turn.per] : null

                x: turn.off(shout.at)
                y: shout.at * turn.tall
                width: root.width
                height: turn.tall

                Rectangle {
                    x: -60
                    y: -0.5
                    width: parent.width + 120
                    height: parent.height + 1
                    color: shout.filled ? turn.ink : turn.ground
                    visible: !turn.coming
                }

                Fitted {
                    x: 40
                    y: 17
                    width: parent.width - 80
                    height: parent.height - 34
                    text: shout.said !== null ? shout.said.text : ""
                    ink: shout.said !== null ? shout.said.ink : Qt.rect(0, 0, 1, 1)
                    pieces: turn.timed && shout.said !== null && height > 1 ? Screens.rowPiecesOf(rule, shout.said, width, height) : []
                    since: (s, i) => turn.since(s, i) - 0.012 * shout.at
                    away: root.width * (turn.fromRight ? -1 : 1)
                    font: rule.font
                    color: shout.filled ? turn.ground : turn.ink
                }
            }

            s: root.s
            rests: true
            hold: 99
            z: turn.n === root.s.k ? 1 : 0

            Item {
                x: 23 * turn.shake * Math.sin(turn.struck * 95)
                y: 18 * turn.shake * Math.cos(turn.struck * 78)
                width: root.width
                height: root.height

                Repeater {
                    model: turn.count
                    delegate: Shout {
                        required property int index
                        at: index
                    }
                }

                // Over the row it fills rather than in it, so that no letters
                // are made again as it steps.
                Repeater {
                    model: turn.per
                    delegate: Shout {
                        required property int index
                        at: root.steps % Math.max(1, turn.chant.times) * turn.per + index
                        filled: true
                    }
                }
            }
        }
    }
}
