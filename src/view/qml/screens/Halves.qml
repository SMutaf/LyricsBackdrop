import QtQuick

import "screens.js" as Screens

// One half is the time, the other the line. A new line comes in from the right,
// the next from the left, and the two colours change places. Where it is known when each
// word is sung it is drawn up out of its row then.
Item {
    id: root

    required property var s

    readonly property real half: root.width / 2
    readonly property int l: root.s.l
    readonly property bool onRight: root.l % 2 === 0
    readonly property bool silent: root.s.now.rest

    // How far the line that is on has come in, and out again before a silence.
    readonly property real come: root.l < 0 ? 0 : Screens.out(root.s.lineAge / 0.62)
    readonly property real gone: root.silent && root.l >= 0 ? Screens.inOut(root.s.age / 0.8) : root.silent ? 1 : 0
    // Whether it follows a line, which it pushes across, or a silence.
    readonly property bool follows: root.l > 0 && root.l < root.s.lines.length && !root.s.lines[root.l].after

    // The two colours by turns: what line n is written on, and what it is written in,
    // which the clock stands on. The same for every line where they are not to change
    // places.
    function under(n) { return root.s.options.swap && Math.abs(n) % 2 === 1 ? root.s.options.lyrics : root.s.options.background; }
    function over(n) { return root.s.options.swap && Math.abs(n) % 2 === 1 ? root.s.options.background : root.s.options.lyrics; }

    // Where the time stands.
    readonly property real room: root.follows && !root.silent ? root.half
                                                              : root.width - root.half * (root.silent ? 1 - root.gone : root.come)
    readonly property real clockX: {
        if (root.follows && !root.silent) {
            return root.onRight ? root.half * (1 - root.come) : root.half * root.come;
        }
        return root.onRight ? 0 : root.width - root.room;
    }
    readonly property real wide: Screens.clamp((root.room - root.half) / root.half)

    Rectangle { anchors.fill: parent; color: root.over(root.l) }

    // The clock stands on the colour the words are not on, and turns with them.
    component Face: Item {
        id: pane

        // The line it stands beside.
        property int beside: 0

        clip: true
        height: root.height
        visible: width > 0.5

        Rectangle { anchors.fill: parent; color: root.over(pane.beside) }

        Repeater {
            model: 2

            delegate: Digits {
                id: pair

                required property int index

                readonly property real middle: root.clockX + root.room / 2 - pane.x

                x: Screens.mix(pair.middle - 370, pair.index ? pair.middle + 40 : pair.middle - 840, root.wide)
                y: root.height / 2 + Screens.mix(pair.index ? 26 : -460, -400, root.wide)
                width: Screens.mix(740, 800, root.wide)
                height: Screens.mix(434, 800, root.wide)
                text: pair.index === 0 ? root.s.hourText : root.s.minuteText
                face: "Oswald"
                stretch: 1.3
                color: root.under(pane.beside)
            }
        }
    }

    readonly property real turned: root.follows && !root.silent ? root.come : 1
    readonly property real seam: root.onRight ? root.clockX + root.room * (1 - root.turned) : root.clockX + root.room * root.turned

    Face {
        x: root.clockX
        width: root.seam - root.clockX
        beside: root.onRight ? root.l - 1 : root.l
    }
    Face {
        x: root.seam
        width: root.clockX + root.room - root.seam
        beside: root.onRight ? root.l : root.l - 1
    }

    Repeater {
        model: 2

        delegate: Rectangle {
            id: side

            required property int index

            readonly property int n: side.index === 0 ? root.s.evenLine : root.s.oddLine
            readonly property bool coming: side.n > root.l
            readonly property bool ahead: side.n === root.l
            readonly property var it: side.n >= 0 && side.n < root.s.lines.length ? root.s.lines[side.n] : null
            readonly property var said: side.it === null ? ({ timed: false, list: [] }) : Screens.wordsOf(side.it, side.it.text)

            x: {
                if (side.coming) {
                    // Out of sight, being made ready.
                    return root.width;
                }
                if (!side.ahead) {
                    // Pushed out the way it came.
                    return root.onRight ? -root.half * root.come : root.half * (1 + root.come);
                }
                const there = root.half * (root.silent ? 1 - root.gone : root.come);
                return root.onRight ? root.width - there : there - root.half;
            }
            width: root.half
            height: root.height
            color: root.under(side.n)
            visible: side.it !== null && (side.coming || (side.ahead ? x < root.width && x > -root.half
                                                                 : root.follows && !root.silent && root.come < 1))

            Poster {
                x: 80
                y: 80
                width: root.half - 160
                height: root.height - 160
                text: side.it !== null ? root.s.capitals(side.it.text) : ""
                pieces: !side.said.timed ? [] : side.said.list.map(word => Object.assign({}, word, { text: root.s.capitals(word.text) }))
                since: (s, i) => side.ahead && !root.silent ? root.s.sung(s, i) : 9
                color: root.over(side.n)
            }
        }
    }
}
