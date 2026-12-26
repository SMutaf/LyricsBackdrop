import QtQuick

import "board.js" as Board

// The split-flap board of a station with its clock beside it, both on one grid.
// Each letter has a tile of its own and turns to the next line's flap by flap, or where it
// is known when each word is sung the tiles are cleared and turn to it then; while nobody sings the board says what day it is.
Item {
    id: root

    required property var s
    // The tiles take their time, so they set out a little early.
    readonly property real lead: 0.2

    // As words rather than as a date, which is another one with every minute and
    // would have the board made anew each time.
    readonly property string weekday: root.dated("dddd")
    readonly property string day: root.dated("d MMMM")
    function dated(how) {
        const here = Qt.locale();
        return root.s.today.toLocaleDateString(here, how).toLocaleUpperCase(here.name);
    }

    // One board for the whole song, with the largest tiles that every line of it
    // has room on.
    readonly property var board: Board.boardFor(root.s.lines.map(line => root.s.capitals(line.text)).concat([root.weekday, root.day]),
                                                Math.max(200, root.width - 180),
                                                Math.max(100, Math.min(root.height - 180, (root.width - 180) * 0.52)),
                                                root.s.pixel)

    // As one text, which stays the same from song to song where the letters do, so
    // that they are not all drawn again.
    readonly property string alphabet: root.board.drum.join("\n")

    component Held: Said {
        id: held

        readonly property var tiles: root.cells(held)
        s: root.s
        visible: false
    }

    Held { id: even; index: 0 }
    Held { id: odd; index: 1 }

    function cells(held) {
        const turn = root.s.turns[held.n];
        const rows = turn === undefined || turn.rest
                   ? Board.rowsOf(root.weekday, root.board.columns, 0).concat(Board.rowsOf(root.day, root.board.columns, 0))
                   : Board.rowsOf(held.timed ? held.capitals : root.s.capitals(turn.text), root.board.columns, root.board.rows);
        return Board.laid(rows, root.board.columns, root.board.rows);
    }

    // The time as it is, rather than on its way there from midnight.
    Component.onCompleted: root.s.tick()

    Rectangle { anchors.fill: parent; color: root.s.options.background }

    Item {
        id: both

        readonly property real edge: 26

        width: clock.width + root.board.apart / root.s.pixel + words.width
        height: words.height
        // On whole pixels, so that no tile is drawn between two of them.
        x: Math.round((root.width - width) / 2 * root.s.pixel) / root.s.pixel
        y: Math.round((root.height - height) / 2 * root.s.pixel) / root.s.pixel

        Rectangle {
            x: -both.edge
            y: -both.edge
            width: parent.width + both.edge * 2
            height: parent.height + both.edge * 2
            radius: 34
            color: "#0a0a0b"
        }

        Tiles {
            id: clock

            property string before: ""
            readonly property string time: root.s.hourText + root.s.minuteText

            columns: 2
            rows: 2
            across: root.board.digitAcross
            tall: root.board.digitTall
            gap: root.board.gap
            pixel: root.s.pixel
            drum: Array.from(" 0123456789")
            even: Array.from(clock.before)
            odd: Array.from(clock.time)
            second: true
            weight: 600
            capital: 0.72
            most: 1
            last: 0.42
            sweep: 0.14

            onTimeChanged: {
                if (clock.before === "" || !root.s.running) {
                    clock.before = clock.time;
                } else {
                    falling.restart();
                }
            }

            NumberAnimation {
                id: falling

                target: clock
                property: "age"
                from: 0
                to: 0.7
                duration: 700
                onFinished: { clock.before = clock.time; clock.age = 9; }
            }
        }

        Tiles {
            id: words

            objectName: "flapTiles"

            x: clock.width + root.board.apart / root.s.pixel
            columns: root.board.columns
            rows: root.board.rows
            across: root.board.across
            tall: root.board.tall
            gap: root.board.gap
            pixel: root.s.pixel
            drum: root.alphabet.split("\n")
            even: even.tiles.map(tile => tile.letter)
            odd: odd.tiles.map(tile => tile.letter)
            evenMoments: even.tiles.map(tile => tile.s / Math.max(0.5, even.span))
            oddMoments: odd.tiles.map(tile => tile.s / Math.max(0.5, odd.span))
            told: (second ? odd : even).told
            second: root.s.k % 2 !== 0
            age: root.s.age
        }
    }
}
