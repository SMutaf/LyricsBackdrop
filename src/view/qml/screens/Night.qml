import QtQuick

import "screens.js" as Screens

// Lamps for a dark room, red ones unless others are chosen. A line is swept in between them and the time is
// small below; when nobody sings the dots are the time.
Item {
    id: root

    required property var s

    // As many dots as are square, and enough of them across for the time.
    readonly property int across: Math.max(112, 2 * Math.round(63 * root.width / root.height / 2))
    readonly property int down: Math.round(root.across * root.height / root.width)

    // One of the two boards: what the dots say, small enough that each dot is a
    // few of its pixels.
    component Board: Item {
        id: board

        property int index: 0
        readonly property int n: board.index === 0 ? root.s.evenTurn : root.s.oddTurn
        readonly property var it: board.n >= 0 && board.n < root.s.turns.length ? root.s.turns[board.n] : Screens.nothing
        property alias picture: source

        Item {
            id: sheet

            width: root.across * 10
            height: root.down * 10

            Poster {
                id: poster

                x: 60
                y: 40
                width: sheet.width - 120
                height: sheet.height - 170
                visible: !board.it.rest
                text: board.it.rest ? "" : root.s.capitals(board.it.text)
                onRowsChanged: source.scheduleUpdate()
            }

            Row {
                anchors.centerIn: parent
                spacing: 14
                visible: board.it.rest

                onVisibleChanged: source.scheduleUpdate()

                Digits { width: 480; height: 470; stretch: 1.1; face: "Oswald"; text: root.s.hourText; onTextChanged: source.scheduleUpdate() }
                Column {
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 110
                    Rectangle { width: 58; height: 58 }
                    Rectangle { width: 58; height: 58 }
                }
                Digits { width: 480; height: 470; stretch: 1.1; face: "Oswald"; text: root.s.minuteText; onTextChanged: source.scheduleUpdate() }
            }
        }

        ShaderEffectSource {
            id: source

            sourceItem: sheet
            hideSource: true
            live: false
            visible: false
            // Four of its pixels to a dot each way, which the shader averages.
            textureSize: Qt.size(root.across * 4, root.down * 4)
        }
    }

    Board { id: even; index: 0 }
    Board { id: odd; index: 1 }

    // The small time, a dot to a dot.
    readonly property var shapes: ({
        "0": "111101101101111", "1": "010110010010111", "2": "111001111100111", "3": "111001111001111", "4": "101101111001001",
        "5": "111100111001111", "6": "111100111101111", "7": "111001010010010", "8": "111101111101111", "9": "111101111001111",
        ":": "000010000010000"
    })

    Item {
        id: small

        width: root.across
        height: root.down

        readonly property string time: root.s.hourText + ":" + root.s.minuteText
        onTimeChanged: smallPicture.scheduleUpdate()

        Repeater {
            model: 5

            delegate: Item {
                id: sign

                required property int index
                // The colon is narrower than a digit.
                readonly property int from: [0, 4, 7, 10, 14][sign.index]

                x: 6 + sign.from
                y: root.down - 9

                Repeater {
                    model: 15

                    delegate: Rectangle {
                        required property int index

                        x: index % 3
                        y: Math.floor(index / 3)
                        width: 1
                        height: 1
                        antialiasing: false
                        visible: root.shapes[small.time.charAt(sign.index)].charAt(index) === "1"
                        onVisibleChanged: smallPicture.scheduleUpdate()
                    }
                }
            }
        }
    }

    ShaderEffectSource {
        id: smallPicture

        sourceItem: small
        hideSource: true
        live: false
        visible: false
        smooth: false
        textureSize: Qt.size(root.across, root.down)
    }

    // A ring goes out from the middle with every kick.
    property real hit: 9
    property real loud: 0
    property real wasKick: 0

    Connections {
        target: root.s

        function onKickChanged() {
            if (root.s.kick > root.wasKick + 0.12 && root.s.kick > 0.3) {
                root.hit = 0;
                root.loud = root.s.kick;
            }
            root.wasKick = root.s.kick;
        }
    }

    FrameAnimation {
        running: root.hit < 1.4 && root.s.running
        onTriggered: root.hit += Math.min(0.1, frameTime)
    }

    ShaderEffect {
        anchors.fill: parent

        property var now: root.s.k % 2 === 0 ? even.picture : odd.picture
        property var was: root.s.k % 2 === 0 ? odd.picture : even.picture
        property var small: smallPicture
        // Dark, with a breath of the lamps in it.
        property color ground: Qt.rgba(lit.r * 0.02, lit.g * 0.02, lit.b * 0.02, 1)
        property color lit: root.s.options.lamps
        property vector2d dots: Qt.vector2d(root.across, root.down)
        property vector2d room: Qt.vector2d(root.width, root.height)
        property real grain: 1 / Math.max(0.01, root.s.pixel)
        property real age: root.s.k > 0 ? root.s.age : 9
        property real side: root.s.k % 2
        property real showSmall: Screens.clamp(1 - root.s.rest * 2)
        property real hit: root.hit
        property real loud: root.loud

        fragmentShader: "qrc:/lw/view/screen_dots.frag.qsb"
    }
}
