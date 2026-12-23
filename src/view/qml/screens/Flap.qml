import QtQuick

import "screens.js" as Screens

// A flap clock with a board beside it. Its leaves turn once for a new line, and
// while nobody sings the board says what day it is.
Item {
    id: root

    required property var s

    readonly property color ink: "#f7f1e6"
    readonly property color ground: "#ee6a26"
    readonly property real boardWidth: root.width - 740

    Rectangle { anchors.fill: parent; color: root.ground }

    // --- the board ------------------------------------------------------------

    FontMetrics {
        id: rule
        font.family: "Oswald"
        font.weight: 500
        font.pixelSize: 200
    }

    // Four rows whatever it says, with what it says in the middle of them.
    function board(turn) {
        const rows = ["", "", "", ""];
        let said;
        if (turn === undefined || turn.rest) {
            const day = Qt.locale();
            said = [root.s.today.toLocaleDateString(day, "dddd"), root.s.today.toLocaleDateString(day, "d MMMM")]
                       .map(t => t.toLocaleUpperCase(day.name));
        } else {
            said = Screens.blockOf(rule, root.s.capitals(turn.text), { size: 152, width: root.boardWidth - 130, most: 4 - Math.floor(turn.text.length / 60) })
                       .rows.map(row => row.text);
        }
        // Longer than the board: the last row takes what is left.
        while (said.length > 4) {
            said[3] += " " + said.splice(4, 1)[0];
        }
        const top = Math.floor((4 - said.length) / 2);
        for (let i = 0; i < said.length; ++i) {
            rows[top + i] = said[i];
        }
        return rows;
    }

    readonly property var now: root.board(root.s.turns[root.s.k])
    readonly property var was: root.board(root.s.k > 0 ? root.s.turns[root.s.k - 1] : undefined)

    Repeater {
        model: 4

        delegate: Leaf {
            id: row

            required property int index

            readonly property real u: Screens.clamp((root.s.age - row.index * 0.05) / 0.36)

            x: 650
            y: root.height / 2 - 450 + row.index * 230
            width: root.boardWidth
            height: 210
            hinge: root.ground
            from: root.was[row.index]
            to: root.now[row.index]
            // Let go slowly and landing with its own weight.
            turn: row.from === row.to ? 1 : row.u * row.u * (1.7 - 0.7 * row.u)

            writing: Component {
                Item {
                    id: say

                    property string text

                    Text {
                        x: 48
                        y: parent.height / 2 + 60 - baselineOffset
                        width: say.width - 80
                        text: say.text
                        color: root.ink
                        font.family: "Oswald"
                        font.weight: 500
                        font.pixelSize: 152
                        // A row too long for the board is written smaller.
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 40
                        renderType: Text.CurveRendering
                    }
                }
            }
        }
    }

    // --- the clock -------------------------------------------------------------

    Repeater {
        model: 2

        delegate: Leaf {
            id: leaf

            required property int index

            readonly property string time: leaf.index === 0 ? root.s.hourText : root.s.minuteText
            property string before: ""

            x: 90
            y: root.height / 2 - 450 + leaf.index * 460
            width: 520
            height: 440
            hinge: root.ground
            from: leaf.before
            to: leaf.time

            onTimeChanged: {
                if (leaf.before === "" || !root.s.running) {
                    leaf.before = leaf.time;
                    return;
                }
                falling.restart();
            }

            NumberAnimation {
                id: falling

                target: leaf
                property: "turn"
                from: 0
                to: 1
                duration: 460
                easing.type: Easing.InQuad
                onFinished: leaf.before = leaf.time
            }

            writing: Component {
                Item {
                    id: digits

                    property string text

                    Digits {
                        x: 34
                        y: 50
                        width: digits.width - 68
                        height: digits.height - 100
                        text: digits.text
                        face: "Oswald"
                        weight: 600
                        color: root.ink
                    }
                }
            }
        }
    }
}
