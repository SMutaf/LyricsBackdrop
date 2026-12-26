import QtQuick

import "screens.js" as Screens

// The sky of the hour it is over the sea, the line coming up from behind it, and
// the time beside the sun.
Item {
    id: root

    required property var s

    readonly property real sea: root.height * 0.704
    readonly property real clock: root.s.hour + root.s.minute / 60

    readonly property var skies: [
        [0, "#070b18", "#1d2850"], [5, "#141a42", "#a8637a"], [6.5, "#5a5b9c", "#ffbf8c"], [9, "#4d95dd", "#dfeaf0"],
        [13, "#2d7fdc", "#c9e4f5"], [16.5, "#4a82c8", "#f6dcae"], [18.5, "#4a2c68", "#ff9a5c"], [20, "#171b44", "#b05a74"],
        [22, "#090d20", "#2a3560"], [24, "#070b18", "#1d2850"]
    ]

    function blend(a, b, t) {
        const p = Qt.color(a), q = Qt.color(b);
        return Qt.rgba(Screens.mix(p.r, q.r, t), Screens.mix(p.g, q.g, t), Screens.mix(p.b, q.b, t), 1);
    }
    function light(c) { return 0.3 * c.r + 0.59 * c.g + 0.11 * c.b; }

    readonly property int part: {
        let i = 0;
        while (i + 2 < root.skies.length && root.clock >= root.skies[i + 1][0]) { ++i; }
        return i;
    }
    readonly property real along: (root.clock - root.skies[root.part][0]) / (root.skies[root.part + 1][0] - root.skies[root.part][0])
    readonly property color high: root.blend(root.skies[root.part][1], root.skies[root.part + 1][1], root.along)
    readonly property color low: root.blend(root.skies[root.part][2], root.skies[root.part + 1][2], root.along)

    readonly property bool day: root.clock > 5.6 && root.clock < 19
    readonly property real course: root.day ? (root.clock - 5.6) / 13.4 : ((root.clock + 5) % 24) / 10.6
    readonly property color body: root.day ? "#fff4da" : "#dfe6f5"
    readonly property color ink: root.light(root.blend(root.high, root.low, 0.7)) > 0.62 ? "#14284f" : "#fffaf0"

    Rectangle {
        width: root.width
        height: root.sea
        gradient: Gradient {
            GradientStop { position: 0; color: root.high }
            GradientStop { position: 1; color: root.low }
        }
    }
    Rectangle {
        y: root.sea
        width: root.width
        height: root.height - y
        color: root.blend(root.high, root.low, 0.18)
    }

    // The sun, or the moon, keeps to the upper sky and clear of the words.
    readonly property real sunX: Screens.mix(260, root.width - 260, root.course)
    readonly property real sunY: Screens.mix(205, 460, root.s.rest) - Screens.mix(60, 170, root.s.rest) * Math.sin(root.course * Math.PI)
    readonly property real sunR: Screens.mix(82, 170, root.s.rest)

    Rectangle {
        x: root.sunX - root.sunR
        y: root.sunY - root.sunR
        width: root.sunR * 2
        height: width
        radius: root.sunR
        color: root.body
    }

    Text {
        id: time

        // Written once and shown larger, rather than set again at every size.
        readonly property real size: Screens.mix(118, 300, root.s.rest)
        readonly property bool before: root.sunX > root.width / 2

        text: root.s.hourText + ":" + root.s.minuteText
        color: root.light(root.high) > 0.62 ? "#14284f" : "#fffaf0"
        font.family: "Playfair Display"
        font.weight: 500
        font.pixelSize: 200
        renderType: Text.CurveRendering
        transformOrigin: Item.TopLeft
        scale: time.size / 200
        x: time.before ? root.sunX - root.sunR - 44 - width * scale : root.sunX + root.sunR + 44
        y: root.sunY + Screens.mix(40, 98, root.s.rest) - baselineOffset * scale
    }

    // Its light on the water, as broken as the music, which is the one thing
    // here that answers it.
    Repeater {
        model: 18

        delegate: Rectangle {
            required property int index

            readonly property real u: index / 18
            readonly property real reach: (70 + 300 * u) * (0.3 + 1.2 * root.s.bar(1 - u))

            x: root.sunX - reach / 2
            y: root.sea + 16 + Math.pow(u, 1.2) * (root.height - root.sea - 30)
            width: reach
            height: 3 + 4 * u
            color: root.body
            opacity: 0.5 * (1 - u * 0.6)
        }
    }

    // Nothing of a line is seen below the horizon.
    Item {
        width: root.width
        height: root.sea
        clip: true

        Repeater {
            model: 2

            delegate: Said {
                id: turn

                s: root.s
                hold: 0.5

                readonly property real sunk: (turn.telling ? 0 : 1 - Screens.out(turn.age / 0.7)) + Screens.inOut(turn.gone / 0.3)

                Words {
                    id: words

                    ahead: turn.coming

                    x: root.width / 2
                    // The last row stands a little over the water.
                    y: root.sea - 56 - words.set.h / 2 + words.set.lead * 0.5 - words.set.size * 0.35
                       + turn.sunk * (words.set.h + 90)
                    centred: true
                    text: turn.text
                    pieces: turn.pieces
                    since: turn.since
                    takes: 0.6
                    // Each up out of the sea by itself, where it is known when it is sung.
                    sink: u => (1 - Screens.out(u)) * (words.set.h + 90)
                    face: "Playfair Display"
                    weight: 500
                    size: 200
                    room: root.width - 200
                    tall: root.sea - 330
                    most: 2
                    lead: 1.08
                    color: root.ink
                }
            }
        }
    }
}
