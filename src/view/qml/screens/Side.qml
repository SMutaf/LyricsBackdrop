import QtQuick

import "screens.js" as Screens

// The time on the left and the song going by on the right, one long column that
// moves up by a line at a time.
Item {
    id: root

    required property var s

    readonly property real rest: root.s.rest
    readonly property real gap: 104

    Rectangle { anchors.fill: parent; color: root.s.options.background }

    Repeater {
        model: 2

        delegate: Digits {
            required property int index

            x: Screens.mix(110, (root.width - width) / 2, root.rest)
            y: root.height / 2 - 444 + index * 462
            width: 560
            height: 426
            text: index === 0 ? root.s.hourText : root.s.minuteText
            face: "Oswald"
            weight: 530
            color: root.s.options.clock
        }
    }

    Item {
        id: column

        x: 780
        width: root.width - x
        height: root.height
        clip: true
        visible: opacity > 0
        opacity: Screens.clamp(1 - 1.8 * root.rest)

        readonly property real along: Screens.out(root.s.lineAge / 0.55)

        // The lines round the one that is on. Each keeps its place as the column
        // moves past, and only the one farthest behind becomes the next to come.
        Repeater {
            id: rows

            model: 6

            delegate: Item {
                id: row

                required property int index

                // Of the lines from one or two before to four on, the one that is mine.
                readonly property int n: root.s.firstLine + (((row.index - root.s.firstLine) % 6) + 6) % 6
                readonly property var it: row.n >= 0 && row.n < root.s.lines.length ? root.s.lines[row.n] : null
                readonly property alias tall: words.tallness
                // The words light up in their line, which is there before them.
                readonly property var said: row.it !== null ? Screens.wordsOf(row.it, row.it.text) : ({ timed: false, list: [] })
                readonly property real on: row.n === root.s.l ? column.along : row.n === root.s.l - 1 ? 1 - column.along : 0

                x: 20
                y: root.height / 2 + column.placeOf(row.n)
                opacity: row.said.timed ? 1 : Screens.mix(0.2, 1, row.on)
                visible: row.it !== null

                Words {
                    id: words

                    readonly property real tallness: words.set.h

                    text: row.it !== null ? row.it.text : ""
                    pieces: row.said.timed ? row.said.list : []
                    since: (s, i) => row.n === root.s.l && !root.s.now.rest ? root.s.sung(s, i) : 9
                    takes: 0.3
                    seen: u => Screens.mix(0.2, 1, row.on * Screens.clamp(u * 2))
                    sink: (u, lead) => -0.09 * lead * Math.sin(Math.PI * u)
                    face: root.s.plainFace
                    weight: 600
                    tight: -0.022
                    color: root.s.options.lyrics
                    size: 132
                    room: column.width - 100
                    most: 4
                }
            }
        }

        // How far below the middle line n is, by how tall the ones between are.
        function tallOf(n) {
            const row = rows.itemAt(((n % 6) + 6) % 6);
            return row !== null && row.n === n && row.it !== null ? row.tall : 0;
        }
        function placeOf(n) {
            const l = root.s.l;
            if (rows.count < 6) {
                return 4000;
            }
            const step = l > 0 ? (column.tallOf(l - 1) + column.tallOf(l)) / 2 + root.gap : 0;
            let at = l < 0 && n >= 0 ? 0 : step * (1 - column.along);
            for (let i = Math.max(l, 0); i < n; ++i) {
                at += (column.tallOf(i) + column.tallOf(i + 1)) / 2 + root.gap;
            }
            return n < l ? at - step * (l - n) : at;
        }

        Repeater {
            model: 2

            delegate: Rectangle {
                required property int index

                width: column.width
                height: 190
                y: index === 0 ? 0 : column.height - height
                rotation: index === 0 ? 0 : 180
                gradient: Gradient {
                    GradientStop { position: 0; color: root.s.options.background }
                    GradientStop { position: 1; color: Qt.alpha(root.s.options.background, 0) }
                }
            }
        }
    }
}
