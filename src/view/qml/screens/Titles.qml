import QtQuick

import "screens.js" as Screens
import "titles.js" as Titles

// Every line set another way and as large as the screen lets it be, and the next one
// takes the screen from it.
Item {
    id: root

    required property var s

    Rectangle {
        anchors.fill: parent
        color: Titles.palettes[0][0]
    }

    FontMetrics {
        id: tall
        font.family: "Oswald"
        font.weight: 700
        font.pixelSize: 200
    }

    FontMetrics {
        id: wide
        font.family: "Archivo Black"
        font.pixelSize: 200
    }

    readonly property bool ready: tall.font.pixelSize === 200 && wide.font.pixelSize === 200 && root.width > 200

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            objectName: "titlesTurn"

            readonly property var palette: Titles.paletteOf(turn.n)
            readonly property var plan: !root.ready || turn.text === "" ? Titles.empty
                : turn.it.rest ? Titles.cardOf({ tall: tall, wide: wide }, root.s.capitals(turn.text),
                                               root.s.title !== "" ? root.s.capitals(root.s.artist) : "", root.width, root.height)
                : Titles.planOf(turn.it.l, { tall: tall, wide: wide }, turn.words.list,
                                turn.words.list.map(word => ({ text: root.s.capitals(word.text), space: word.space })),
                                turn.timed, root.width, root.height, turn.it.end - turn.it.t, root.s.posed)
            readonly property var frame: Titles.frameOf(turn.plan, turn.palette, turn.coming ? null : turn.since,
                                                        turn.coming ? 0 : root.s.t)

            // How it takes the screen, and how far it has: from the left, from below,
            // as a disc or from the right. The one before is pushed out of the way.
            readonly property bool on: turn.n === root.s.k
            readonly property int way: (turn.on ? turn.n : turn.n + 1) % 4
            readonly property real taken: turn.coming ? 1 : Screens.inOut(root.s.age / 0.42)
            readonly property real aside: turn.on ? 1 - turn.taken : -0.3 * turn.taken

            s: root.s
            rests: true
            hold: 99
            z: turn.on ? 1 : 0

            Item {
                id: view

                readonly property bool disc: turn.on && turn.way === 2 && turn.taken < 1
                readonly property real across: disc ? turn.taken * 1.04 * Math.hypot(root.width, root.height) : 0

                x: turn.way === 3 ? turn.aside * root.width : disc ? Math.max(0, (root.width - across) / 2) : 0
                y: turn.way === 1 ? turn.aside * root.height : disc ? Math.max(0, (root.height - across) / 2) : 0
                width: disc ? Math.min(root.width, across) : turn.on && turn.way === 0 ? root.width * turn.taken : root.width
                height: disc ? Math.min(root.height, across) : root.height
                clip: turn.on && turn.taken < 1

                Rectangle {
                    anchors.centerIn: parent
                    width: view.disc ? view.across : parent.width
                    height: view.disc ? view.across : parent.height
                    radius: view.across / 2
                    color: turn.palette[0]
                }

                Repeater {
                    model: turn.plan.cells.length

                    delegate: Item {
                        id: cell

                        required property int index
                        readonly property var what: turn.plan.cells[cell.index] || null
                        readonly property var at: turn.frame[cell.index] || Titles.off

                        // On the screen, wherever the view of it begins.
                        x: cell.at.x - (view.disc ? view.x : 0)
                        y: cell.at.y - (view.disc ? view.y : 0)
                        width: cell.at.w
                        height: cell.at.h
                        visible: cell.at.on
                        opacity: cell.at.seen
                        clip: cell.at.clip

                        Rectangle {
                            anchors.fill: parent
                            visible: cell.at.ground !== ""
                            color: visible ? cell.at.ground : "transparent"
                        }

                        Item {
                            x: cell.at.cx
                            y: cell.at.cy
                            transform: [
                                Scale { xScale: cell.at.sx; yScale: cell.at.sy },
                                Rotation { angle: cell.at.turn }
                            ]

                            Text {
                                x: cell.what !== null ? cell.what.px : 0
                                y: (cell.what !== null ? cell.what.py : 0) - baselineOffset
                                text: cell.what !== null ? cell.what.text : ""
                                color: cell.at.ink
                                font: cell.what !== null && cell.what.face === "wide" ? wide.font : tall.font
                                renderType: Text.CurveRendering
                            }
                        }
                    }
                }
            }
        }
    }
}
