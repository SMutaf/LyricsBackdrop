import QtQuick

import "card_specs.js" as Specs

// A music player in a terminal: everything in one monospaced face, panes drawn
// in lines, and one colour besides the greys, the cover's.
//
// A header with the song and the time. A pane named "now playing", with the
// cover the way a terminal shows a picture, in big square cells, and beside it
// the song, the singer, how long it has been on and the music in block
// characters. A pane named "lyrics", its rows numbered: the line being typed
// is lit across the pane, with the one before it over it and the one to come
// under it. A status line at the foot.
CardPlate {
    id: look

    look: "terminal"
    telling: true
    counting: true

    readonly property color ground: "#0d1118"
    readonly property color line: "#39424f"
    readonly property color text: "#e6edf3"
    readonly property color dim: "#8f99a5"
    readonly property color accent: Qt.hsla(look.base.hslHue >= 0 && look.base.hslSaturation > 0.08 ? look.base.hslHue : 0.58,
                                            look.base.hslSaturation > 0.08 || look.base.hslHue < 0 ? 0.92 : 0.3, 0.775, 1)
    readonly property int number: look.card !== null ? Math.max(1, look.card.lineNumber) : 1

    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 59
    }

    component Mono: CardType {
        u: look.u
        color: look.text
        font.family: Specs.mono
    }

    Rectangle {
        anchors.fill: parent
        color: look.ground
    }
    Rectangle {
        width: look.w
        height: look.at(52)
        color: "#161b24"

        Rectangle {
            y: parent.height - 1
            width: parent.width
            height: 1
            color: "#262d38"
        }
    }
    Mono {
        x: look.at(28)
        width: look.at(880)
        down: 0
        tall: 51
        size: 20
        text: look.title
        font.weight: Font.DemiBold
    }
    Mono {
        x: look.at(912)
        width: look.at(140)
        down: 0
        tall: 51
        size: 20
        horizontalAlignment: Text.AlignRight
        text: Qt.formatTime(look.now, "HH:mm")
        color: "#8b949e"
    }

    // A pane, its name cut into its top edge.
    component Pane: Item {
        id: pane

        property string name: ""

        x: look.at(28)
        width: look.at(1024)

        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: look.px(1.5)
            border.color: look.line
            radius: look.at(7)
        }
        Rectangle {
            x: look.at(20)
            y: look.at(-16)
            width: label.implicitWidth + look.at(24)
            height: look.at(32)
            color: look.ground

            Mono {
                id: label

                x: look.at(12)
                width: implicitWidth
                down: 0
                tall: 32
                size: 22
                text: pane.name
                color: look.accent
                font.weight: Font.DemiBold
            }
        }
    }

    Pane {
        id: playingPane

        y: look.at(84)
        height: look.at(270)
        name: "now playing"

        // The cover, in square cells: drawn fifty-four across and shown
        // without smoothing, so each cell is one colour with a hard edge.
        CardCover {
            id: picture

            x: look.at(24)
            y: look.at(26)
            width: 54
            height: 54
            visible: false
            art: look.art
            colour: look.base
        }
        ShaderEffectSource {
            x: picture.x
            y: picture.y
            width: look.at(216)
            height: width
            sourceItem: picture
            hideSource: false
            live: true
            smooth: false
            textureSize: Qt.size(54, 54)
        }

        Mono {
            x: look.at(274)
            width: look.at(720)
            down: 23
            tall: 44
            size: 32
            text: look.title
            color: look.accent
            font.weight: Font.Bold
        }
        Mono {
            x: look.at(274)
            width: look.at(720)
            down: 68
            tall: 34
            size: 24
            text: look.artist
        }

        // How far along: a heavy line as far as the song has gone, and how
        // long it has been on, out of how long it is.
        Rectangle {
            id: gone

            // As far as the time leaves it.
            readonly property real wide: Math.round(look.at(710) - time.implicitWidth - look.at(26))

            x: look.at(274)
            y: look.at(140)
            width: gone.wide
            height: look.px(3)
            color: "#3f4856"

            CardFill {
                anchors.fill: parent
                share: look.progress
                color: look.accent
            }
        }
        Mono {
            id: time

            x: look.at(684)
            width: look.at(300)
            down: 124
            tall: 34
            size: 23
            horizontalAlignment: Text.AlignRight
            text: look.timed(" / ")
        }

        // The music, in block characters, which stand in eight heights.
        Repeater {
            model: bands.count

            Rectangle {
                required property int index

                readonly property int eighths: Math.max(1, Math.min(8, Math.round(bands.at(index) * 8.5)))

                x: look.at(274 + index * 12.04)
                y: look.at(242) - height
                width: look.px(9.5)
                height: Math.round(eighths * 8.25 * look.u)
                color: look.accent
            }
        }
    }

    Pane {
        y: look.at(392)
        height: look.at(324)
        name: "lyrics"

        component Row_: Item {
            id: row

            property int by: 0
            readonly property bool there: line.words !== ""

            width: parent.width
            height: look.at(46)

            Mono {
                x: 0
                width: look.at(72)
                down: 0
                tall: 46
                size: 24
                horizontalAlignment: Text.AlignRight
                text: row.there ? look.number + row.by : ""
                color: "#5d6674"
            }
            CardLine {
                id: line

                card: look.card
                by: row.by
                x: look.at(103)
                width: look.at(884)
                height: parent.height
                size: look.pt(27)
                verticalAlignment: Text.AlignVCenter
                color: look.dim
                font.family: Specs.mono
            }
        }

        Row_ {
            by: -1
            y: look.at(34)
        }
        Rectangle {
            y: look.at(88)
            x: look.px(1.5)
            width: parent.width - look.px(1.5) * 2
            height: look.at(132)
            color: Qt.rgba(look.accent.r, look.accent.g, look.accent.b, 0.13)

            Rectangle {
                width: look.px(5)
                height: parent.height
                color: look.accent
            }
            Mono {
                x: look.at(-1)
                width: look.at(72)
                down: 0
                tall: 132
                size: 24
                horizontalAlignment: Text.AlignRight
                text: look.card !== null && look.card.lineCount > 0 ? look.number : ""
                color: look.accent
            }
        }
        Row_ {
            by: 1
            y: look.at(234)
        }
    }

    Rectangle {
        x: look.at(28)
        y: look.at(740)
        width: look.at(1024)
        height: look.at(38)
        radius: look.at(5)
        color: "#161b24"

        Rectangle {
            id: mode

            width: state.implicitWidth + look.at(32)
            height: parent.height
            radius: parent.radius
            color: look.accent

            Mono {
                id: state

                x: look.at(16)
                width: implicitWidth
                down: 0
                tall: 38
                size: 20
                text: look.playing ? "PLAY" : "PAUSE"
                color: "#12161d"
                font.weight: Font.Bold
            }
        }
        Mono {
            x: mode.width + look.at(20)
            width: look.at(500)
            down: 0
            tall: 38
            size: 20
            text: look.songLeft === "" ? "" : look.songLeft + " left"
            color: "#a4adb8"
        }
        Mono {
            x: look.at(808)
            width: look.at(200)
            down: 0
            tall: 38
            size: 20
            horizontalAlignment: Text.AlignRight
            text: Math.round(look.progress * 100) + "%"
            color: "#a4adb8"
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: look.at(14)
        color: "transparent"
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.14)
    }
}
