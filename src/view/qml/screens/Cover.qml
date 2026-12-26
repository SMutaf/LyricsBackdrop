import QtQuick

import "screens.js" as Screens

// The digits are windows onto the colours of the record's cover, melted and moving
// through one another, and every other colour is the cover's own too.
Item {
    id: root

    objectName: "coverScreen"

    required property var s

    readonly property var tones: root.s.tones
    readonly property bool covered: art.status === Image.Ready

    Rectangle {
        anchors.fill: parent
        color: root.tones.light
        Behavior on color { ColorAnimation { duration: 500 } }
    }

    // Made soft: digits this large would show how small a picture most covers are.
    // Something of its drawing is left, more than on the Aura card.
    Image {
        id: art

        width: 1130
        height: 1130
        visible: false
        source: root.s.art
        asynchronous: true
        cache: false
        mipmap: true
        retainWhileLoading: true
        onStatusChanged: {
            if (art.status === Image.Ready) {
                soft.renew();
            }
        }
    }

    Soft {
        id: soft

        width: art.width
        height: art.height
        source: art
        by: 11
        pixel: root.s.pixel
        onRoomChanged: soft.renew()
    }

    Item {
        id: digits

        x: Screens.mix(70, (root.width - width) / 2, root.s.rest)
        y: (root.height - height) / 2
        width: 860
        height: 980

        Item {
            id: shapes

            anchors.fill: parent

            Repeater {
                model: 2

                delegate: Digits {
                    id: pair

                    required property int index

                    y: pair.index * 502
                    width: 860
                    height: 478
                    text: pair.index === 0 ? root.s.hourText : root.s.minuteText
                    face: "Archivo Black"
                    weight: 400
                    stretch: 1.1
                    // Without a cover they are digits in its colour.
                    color: root.tones.hot
                    onTextChanged: holes.scheduleUpdate()
                    onColorChanged: holes.scheduleUpdate()
                }
            }
        }

        ShaderEffectSource {
            id: holes

            sourceItem: shapes
            hideSource: root.covered
            live: false
            visible: false
            textureSize: Qt.size(Math.ceil(shapes.width * root.s.pixel), Math.ceil(shapes.height * root.s.pixel))
        }

        ShaderEffect {
            anchors.fill: parent
            visible: root.covered

            property var seen: soft.picture
            property var cut: holes
            property vector2d room: Qt.vector2d(width, height)
            property real pixel: root.s.pixel
            property color sheet: root.tones.light
            // Once round takes each of them about as long as it does on the card.
            property vector2d turns: Qt.vector2d(root.s.t * 2 * Math.PI / 62, -root.s.t * 2 * Math.PI / 81)
            property vector2d sides: Qt.vector2d(1400, 1750)
            property vector2d gone: Qt.vector2d(60 * Math.sin(root.s.t * 0.21), 46 * Math.cos(root.s.t * 0.17))

            fragmentShader: "qrc:/lw/view/screen_window.frag.qsb"
        }
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            s: root.s
            hold: 0.25

            Repeater {
                id: rows

                model: turn.timed ? [] : words.set.rows

                // Each row uncovered from the left, and covered again from there.
                delegate: Item {
                    id: row

                    required property int index
                    required property var modelData

                    readonly property real room: row.modelData.w + 50
                    readonly property real come: Screens.inOut((turn.age - row.index * 0.06) / 0.42)
                    readonly property real went: Screens.inOut(turn.leaving)
                    readonly property real size: words.set.size

                    x: 1010 + row.room * row.went
                    y: root.height / 2 + Screens.baseOf(words.set, 0, row.index) - row.size
                    width: Math.max(0, row.room * (row.come - row.went))
                    height: row.size * 1.35
                    clip: true

                    Text {
                        x: 10 - row.room * row.went
                        y: row.size - baselineOffset
                        text: row.modelData.text
                        color: root.tones.deep
                        font.family: root.s.plainFace
                        font.weight: 700
                        font.pixelSize: row.size
                        font.letterSpacing: -0.022 * row.size
                        font.variableAxes: Screens.cutOf(words.face, words.weight)
                        renderType: Text.CurveRendering
                    }
                }
            }

            // Or each word as it is sung, and all of them covered at once.
            Item {
                readonly property real room: words.set.w + 60
                readonly property real went: Screens.inOut(turn.leaving)

                x: 1010 + room * went
                width: Math.max(0, room * (1 - went))
                height: root.height
                clip: went > 0
                visible: turn.timed

                Words {
                    id: words

                    x: 10 - parent.room * parent.went
                    y: root.height / 2
                    text: turn.text
                    pieces: turn.pieces
                    since: turn.since
                    takes: 0.3
                    unveiled: true
                    color: root.tones.deep
                    face: root.s.plainFace
                    weight: 700
                    tight: -0.022
                    size: 128
                    room: root.width - 1020 - 70
                    most: 5
                }
            }
        }
    }
}
