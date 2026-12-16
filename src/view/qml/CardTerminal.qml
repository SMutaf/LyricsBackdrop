import QtQuick

import "card_specs.js" as Specs

// A music player in a terminal: everything in one monospaced face, boxes
// drawn with lines, and colour only where it means something.
//
// A tab bar across the top. A box headed "now playing" with the cover the
// way a terminal shows a picture -- in big square cells, one colour each --
// and beside it the song in the cover's colour, the singer, whether it is
// playing, how far along as a bar of box-drawing characters and the music
// as a row of block characters rising and falling. A box headed "lyrics"
// with the words in it. A status line at the foot.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property var rhythm: look.card !== null ? look.card.rhythm : null
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"

    readonly property color ground: "#0d1117"
    readonly property color line: "#30363d"
    readonly property color text: "#e6edf3"
    readonly property color dim: "#7d8590"
    readonly property color accent: Qt.hsla(look.base.hslHue >= 0 ? look.base.hslHue : 0.58, 0.7, 0.7, 1)

    readonly property int mono: Math.round(look.w * 0.036)

    // One character cell of Consolas at that size, across.
    readonly property real cell: look.mono * 0.55

    property date now: new Date()

    Timer {
        interval: 15000
        running: true
        repeat: true
        onTriggered: look.now = new Date()
    }

    Rectangle {
        anchors.fill: parent
        color: look.ground
        border.width: 1
        border.color: look.line
    }

    // The tab bar.
    Rectangle {
        x: 1
        y: 1
        width: look.w - 2
        height: look.h * 0.065
        color: "#161b22"

        Row {
            x: look.w * 0.03
            anchors.verticalCenter: parent.verticalCenter
            spacing: look.w * 0.025

            Repeater {
                model: ["1:player", "2:queue", "3:library"]

                Text {
                    required property string modelData
                    required property int index

                    text: modelData
                    color: index === 0 ? look.text : look.dim
                    font.family: "Consolas"
                    font.bold: index === 0
                    font.pixelSize: look.mono
                }
            }
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: look.w * 0.03
            anchors.verticalCenter: parent.verticalCenter
            text: Qt.formatTime(look.now, "HH:mm")
            color: look.dim
            font.family: "Consolas"
            font.pixelSize: look.mono
        }
    }

    // A box drawn in lines, with its name cut into the top edge.
    component Pane: Item {
        property string name: ""

        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: 1
            border.color: look.line
            radius: 3
        }

        Rectangle {
            x: look.w * 0.03
            y: -height / 2
            width: label.implicitWidth + look.w * 0.02
            height: label.implicitHeight
            color: look.ground

            Text {
                id: label

                anchors.centerIn: parent
                text: parent.parent.name
                color: look.accent
                font.family: "Consolas"
                font.bold: true
                font.pixelSize: look.mono
            }
        }
    }

    Pane {
        x: look.w * 0.035
        y: look.h * 0.11
        width: look.w * 0.93
        height: look.h * 0.38
        name: " now playing "
    }

    // The cover, in square cells: drawn eighty across and shown without
    // smoothing, so each cell is one colour with a hard edge.
    CardCover {
        id: picture

        x: look.w * 0.065
        y: look.h * 0.145
        width: look.h * 0.31
        height: width
        visible: false

        art: look.card !== null ? look.card.artwork : ""
        colour: look.base
    }

    ShaderEffectSource {
        anchors.fill: picture
        sourceItem: picture
        hideSource: false
        live: true
        smooth: false
        // Coarse enough to read as a terminal's picture, fine enough that
        // the cover is plainly itself: at forty-four across, faces and
        // lettering were lost.
        textureSize: Qt.size(80, 80)
    }

    Column {
        id: info

        x: picture.x + picture.width + look.w * 0.05
        y: picture.y
        width: look.w * 0.93 + look.w * 0.035 - x - look.w * 0.03
        spacing: look.h * 0.012

        Text {
            width: parent.width
            text: look.card !== null ? look.card.title : ""
            elide: Text.ElideRight
            color: look.accent
            font.family: "Consolas"
            font.bold: true
            font.pixelSize: Math.round(look.mono * 1.2)
        }

        Text {
            width: parent.width
            text: look.card !== null ? look.card.artist : ""
            elide: Text.ElideRight
            color: look.text
            font.family: "Consolas"
            font.pixelSize: look.mono
        }

        Text {
            text: look.playing ? "▶ playing" : "❙❙ paused"
            color: look.dim
            font.family: "Consolas"
            font.pixelSize: look.mono
        }

        // How far along, the way a terminal draws it: a heavy line as far
        // as the song has gone and a light one for the rest, a character
        // cell at a time.
        Row {
            id: bar

            readonly property int cells: 18
            readonly property int done: Math.round(look.progress * bar.cells)

            height: look.mono * 1.2
            spacing: look.w * 0.015

            Item {
                width: look.cell * bar.cells
                height: parent.height

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: Math.max(1, Math.round(look.mono * 0.08))
                    color: look.line
                }

                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: look.cell * bar.done
                    height: Math.max(2, Math.round(look.mono * 0.2))
                    color: look.text
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: Math.round(look.progress * 100) + "%"
                color: look.text
                font.family: "Consolas"
                font.pixelSize: look.mono
            }
        }

        // The music, as a row of block characters: each column a character
        // cell, filled in eighths.
        Item {
            id: blocks

            readonly property int count: 22
            property var levels: []

            width: look.cell * blocks.count
            height: look.mono * 1.5

            Connections {
                target: look.rhythm
                enabled: look.playing && look.rhythm !== null && look.rhythm.active
                function onChanged() {
                    const bins = look.rhythm.bins;
                    const out = [];
                    for (let i = 0; i < blocks.count; ++i) {
                        let level = 0;
                        if (bins.length > 0) {
                            const from = Math.floor(Math.pow(i / blocks.count, 1.35) * bins.length);
                            const to = Math.max(from + 1, Math.floor(Math.pow((i + 1) / blocks.count, 1.35) * bins.length));
                            for (let b = from; b < Math.min(to, bins.length); ++b) {
                                level = Math.max(level, bins[b]);
                            }
                        }
                        out.push(Math.max(1, Math.min(8, Math.round(level * 8.5))));
                    }
                    blocks.levels = out;
                }
            }

            Repeater {
                model: blocks.count

                Rectangle {
                    required property int index

                    readonly property int eighths: blocks.levels.length > index ? blocks.levels[index] : 1

                    x: index * look.cell
                    width: Math.ceil(look.cell)
                    height: blocks.height * eighths / 8
                    y: blocks.height - height
                    color: look.accent
                }
            }
        }
    }

    Pane {
        x: look.w * 0.035
        y: look.h * 0.53
        width: look.w * 0.93
        height: look.h * 0.37
        name: " lyrics "
    }

    // The status line.
    Row {
        x: look.w * 0.035
        y: look.h * 0.92
        height: look.mono * 1.4

        Rectangle {
            width: mode.implicitWidth + look.w * 0.03
            height: parent.height
            color: look.accent

            Text {
                id: mode

                anchors.centerIn: parent
                text: look.playing ? "PLAY" : "PAUSE"
                color: look.ground
                font.family: "Consolas"
                font.bold: true
                font.pixelSize: look.mono
            }
        }

        Rectangle {
            width: where.implicitWidth + look.w * 0.03
            height: parent.height
            color: "#21262d"

            Text {
                id: where

                anchors.centerIn: parent
                text: look.card !== null && look.card.lineCount > 0
                      ? "line " + look.card.lineNumber + "/" + look.card.lineCount : "line -/-"
                color: look.text
                font.family: "Consolas"
                font.pixelSize: look.mono
            }
        }
    }

    Text {
        anchors.right: parent.right
        anchors.rightMargin: look.w * 0.035
        y: look.h * 0.92
        height: look.mono * 1.4
        verticalAlignment: Text.AlignVCenter
        text: "utf-8  " + Math.round(look.progress * 100) + "%"
        color: look.dim
        font.family: "Consolas"
        font.pixelSize: look.mono
    }
}
