import QtQuick

import "screens.js" as Screens

// A concert bill: an empty sheet, a set of rings and the line in a corner. The
// rings turn to a new place with every line, and between them each is pushed on
// round by the drum and by its own part of the music. None changes its size.
Item {
    id: root

    required property var s

    readonly property color ink: "#141517"

    function from(n, i) { return Screens.hash(n * 7.1 + i * 3.3 + 2) * Screens.TAU; }

    // How far the music has turned each, and how fast it is turning it now.
    readonly property var radii: [92, 186, 268, 356, 470, 632]
    property var spun: [0, 0, 0, 0, 0, 0]
    property var speeds: [0, 0, 0, 0, 0, 0]
    property bool turning: false

    // Every other ring the other way, and the wide ones slower, so that all of
    // them go by at about the same pace.
    function spin(seconds) {
        const spun = [], speeds = [];
        let most = 0;
        for (let i = 0; i < 6; ++i) {
            const loud = root.s.bar(i / 6), pace = 420 / (root.radii[i] + 60);
            const goal = (i % 2 === 0 ? 1 : -1) * pace * (Math.pow(loud, 1.3) + 0.8 * root.s.kick);
            // Off at once, and slowing down in its own time.
            const slow = Math.abs(goal) > Math.abs(root.speeds[i]) ? 0.04 : 0.22;
            speeds.push(Screens.mix(root.speeds[i], goal, 1 - Math.exp(-seconds / slow)));
            spun.push((root.spun[i] + speeds[i] * seconds) % Screens.TAU);
            most = Math.max(most, Math.abs(speeds[i]));
        }
        root.speeds = speeds;
        root.spun = spun;
        root.turning = most > 0.004;
    }

    FrameAnimation {
        running: root.s.running && (!root.s.still || root.turning)
        onTriggered: root.spin(Math.min(0.1, frameTime))
    }

    // Where ring i stands and how long it is.
    function ring(i) {
        const a = root.from(root.s.l - 1, i), b = root.from(root.s.l, i);
        const turn = ((b - a + 3 * Math.PI) % Screens.TAU) - Math.PI;
        return Qt.vector2d(a + turn * Screens.inOut((root.s.lineAge - i * 0.035) / 0.75) + root.spun[i],
                           1.7 + Screens.hash(i * 5.7) * 1.6);
    }

    ShaderEffect {
        anchors.fill: parent

        property color ground: "#e8ecee"
        property color ink: root.ink
        property color loud: "#e63a1e"
        property vector2d room: Qt.vector2d(root.width, root.height)
        property vector2d middle: Qt.vector2d(root.width * 0.677, root.height * 0.445)
        property real grain: 1 / Math.max(0.01, root.s.pixel)
        property vector2d ring0: root.ring(0)
        property vector2d ring1: root.ring(1)
        property vector2d ring2: root.ring(2)
        property vector2d ring3: root.ring(3)
        property vector2d ring4: root.ring(4)
        property vector2d ring5: root.ring(5)

        fragmentShader: "qrc:/lw/view/screen_arcs.frag.qsb"
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            s: root.s
            hold: 0.2
            rests: true
            fade: (turn.telling ? 1 : Screens.out(turn.age / 0.35, 3)) * (1 - turn.leaving)

            Words {
                id: words

                ahead: turn.coming

                x: 92
                // From the foot of the sheet up.
                y: root.height - 100 - words.set.h / 2 + words.set.lead * 0.5 - words.set.size * 0.35
                text: turn.text
                pieces: turn.pieces
                since: turn.since
                takes: 0.35
                sink: u => 24 * (1 - Screens.out(u, 3))
                seen: u => Screens.out(u, 3)
                face: root.s.plainFace
                weight: 700
                tight: -0.022
                size: 98
                room: 600
                most: 5
                lead: 1.1
                color: root.ink
            }
        }
    }
}
