import QtQuick

import "screens.js" as Screens

// The digits are windows onto the record's cover, and every colour is the
// cover's own.
Item {
    id: root

    required property var s

    readonly property var tones: root.s.tones
    readonly property bool covered: art.status === Image.Ready

    Rectangle {
        anchors.fill: parent
        color: root.tones.light
        Behavior on color { ColorAnimation { duration: 500 } }
    }

    // At its own size, with its smaller sizes made on the card, so that what is
    // seen through the digits is as sharp as the picture.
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

            property var seen: art
            property var cut: holes
            property vector2d step: Qt.vector2d(1 / width, 1 / height)
            // The cover goes by behind them slowly, as long as the song does.
            readonly property real side: 1130
            property vector2d size: Qt.vector2d(width / side, height / side)
            property vector2d from: Qt.vector2d(0.5 - size.x / 2 - 60 * Math.sin(root.s.t * 0.21) / side,
                                                0.5 - size.y / 2 - 46 * Math.cos(root.s.t * 0.17) / side)

            fragmentShader: "qrc:/lw/view/screen_window.frag.qsb"
        }
    }

    Repeater {
        model: 2

        delegate: Turn {
            id: turn

            s: root.s
            hold: 0.25

            Repeater {
                id: rows

                model: words.set.rows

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

            Words {
                id: words

                visible: false
                text: turn.text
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
