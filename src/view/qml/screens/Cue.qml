import QtQuick

import "screens.js" as Screens

// The song held up on cards, each dropped when its line is over. The next one has all of
// its line on it already, or has each word written on it as it is sung.
Item {
    id: root

    required property var s

    readonly property real u: root.s.k > 0 ? Screens.clamp(root.s.age / 0.6) : 1

    component Card: Item {
        id: card

        property int n: 0
        property string text: ""
        property bool named: false
        property real shade: 0.4
        property bool coming: false
        property var pieces: []
        property var since: null

        width: 1500
        height: 880
        x: (root.width - width) / 2 + 12 * (Screens.hash(card.n * 3.3) - 0.5)
        y: (root.height - height) / 2 + 12 * (Screens.hash(card.n * 4.7) - 0.5)
        rotation: (Screens.hash(card.n * 1.9) - 0.5) * 2.9

        Shade {
            anchors.fill: parent
            soft: 26
            drop: 14
            tone: Qt.alpha(root.s.options.shade, card.shade)
        }

        Rectangle {
            anchors.fill: parent
            color: root.s.options.cards
            antialiasing: true
        }

        Words {
            ahead: card.coming
            x: card.width / 2
            y: card.height / 2 - 6
            centred: true
            text: root.s.capitals(card.text)
            pieces: card.pieces
            since: card.since
            takes: 0.24
            unveiled: true
            face: "Caveat Brush"
            weight: 400
            size: 280
            room: 1320
            tall: 770
            most: 4
            lead: 0.96
            color: card.named ? root.s.options.title : root.s.options.lyrics
        }
    }

    Rectangle { anchors.fill: parent; color: root.s.options.background }

    // The rest of the pile.
    Card {
        n: root.s.k + 60
        transform: Translate { x: 9; y: 13 }
        shade: 0.55
    }

    Repeater {
        model: 2

        delegate: Card {
            id: held

            required property int index

            readonly property bool ahead: held.n >= root.s.k
            readonly property var it: root.s.turns[held.n]

            n: held.index === 0 ? root.s.evenTurn : root.s.oddTurn
            coming: held.n > root.s.k
            z: held.ahead ? 0 : 1
            visible: held.it !== undefined && (held.ahead || root.u < 1)
            opacity: held.coming ? 0.0015 : 1
            named: held.it !== undefined && held.it.rest
            text: held.it === undefined ? "" : held.it.rest ? root.s.restText : held.it.text

            readonly property var said: held.it === undefined ? ({ timed: false, list: [] }) : Screens.wordsOf(held.it, held.text)
            pieces: held.said.timed ? held.said.list.map(word => Object.assign({}, word, { text: root.s.capitals(word.text) })) : []
            since: (s, i) => held.n === root.s.k ? root.s.sung(s, i) : 9

            shade: 0.45

            transform: [
                Rotation {
                    origin.x: held.width / 2
                    origin.y: held.height / 2
                    angle: held.ahead ? 0 : -43 * root.u
                },
                Translate {
                    x: held.ahead ? 0 : -620 * root.u
                    y: held.ahead ? 0 : 1500 * root.u * root.u
                }
            ]
        }
    }
}
