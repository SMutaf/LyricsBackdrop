import QtQuick

// A jukebox's selector: a brushed steel front with a window in it, and in the
// window three title strips. The one playing is lit, with the line being sung
// on it and the song and its singer under a rule; over it is the line before
// and under it the line to come. Below the window the record turns, its label
// the cover, beside the keys, with the two that were pressed still lit.
CardPlate {
    id: look

    look: "jukebox"

    readonly property color wine: look.inked(0.55, 0.3, "#8b1c2c")
    readonly property color tab: look.inked(0.6, 0.46, "#c52e41")

    property real turn: 0
    FrameAnimation {
        running: look.playing
        onTriggered: look.turn = (look.turn + Math.min(0.1, Math.max(0, frameTime)) * 270) % 360
    }

    ShaderEffect {
        anchors.fill: parent

        readonly property size size: Qt.size(width, height)
        property real unit: look.u
        property real depth: 30
        property color base: "#babfc7"

        fragmentShader: "qrc:/lw/view/card_metal.frag.qsb"
    }
    CardSheen {
        anchors.fill: parent
        degrees: 178
        stops: Qt.vector4d(0, 0.22, 0.62, 1)
        c0: Qt.rgba(1, 1, 1, 0.42)
        c1: Qt.rgba(1, 1, 1, 0.05)
        c2: Qt.rgba(1, 1, 1, 0.14)
        c3: Qt.rgba(0.08, 0.1, 0.16, 0.3)
    }

    // --- the window ------------------------------------------------------------

    Item {
        id: window

        x: look.at(34)
        y: look.at(34)
        width: look.at(912)
        height: look.at(570)

        CardEdge {
            anchors.fill: parent
            anchors.margins: -look.at(5)
            radius: look.at(21)
            outside: true
            blur: 4 * look.u
            down: 2 * look.u
            tone: Qt.rgba(0.12, 0.14, 0.19, 0.5)
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -look.px(5.5)
            radius: look.at(21)
            color: "#6e7681"
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -look.px(4)
            radius: look.at(20)
            color: "#e9edf2"
        }
        Rectangle {
            anchors.fill: parent
            radius: look.at(16)
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.darker(look.wine, 1.45) }
                GradientStop { position: 0.5; color: look.wine }
                GradientStop { position: 1.0; color: Qt.darker(look.wine, 1.7) }
            }
        }
        CardEdge {
            anchors.fill: parent
            radius: look.at(16)
            blur: 14 * look.u
            down: 6 * look.u
            tone: Qt.rgba(0, 0, 0, 0.65)
        }

        component Strip: Item {
            id: strip

            property string number: ""
            property bool on: false

            x: look.at(22)
            width: look.at(868)

            CardEdge {
                anchors.fill: parent
                radius: look.at(5)
                outside: true
                blur: (strip.on ? 34 : 5) * look.u
                down: (strip.on ? 0 : 2) * look.u
                tone: strip.on ? Qt.rgba(1, 0.77, 0.24, 0.8) : Qt.rgba(0, 0, 0, 0.45)
            }
            Rectangle {
                anchors.fill: parent
                anchors.margins: -look.at(5)
                radius: look.at(9)
                color: "#ffce45"
                opacity: strip.on ? 1 : 0
            }
            Rectangle {
                anchors.fill: parent
                radius: look.at(5)
                gradient: Gradient {
                    GradientStop { position: 0.0; color: strip.on ? "#fffdf4" : "#fffaf0" }
                    GradientStop { position: 1.0; color: strip.on ? "#fff2d0" : "#fbf0d9" }
                }
            }
            // Its number, on a tab as round as the strip at the left and
            // square at the right.
            Item {
                width: look.at(112)
                height: parent.height
                clip: true

                Rectangle {
                    width: parent.width + radius
                    height: parent.height
                    radius: look.at(5)
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: strip.on ? Qt.lighter(look.tab, 1.12) : "#3769ac" }
                        GradientStop { position: 1.0; color: strip.on ? Qt.darker(look.tab, 1.14) : "#27508b" }
                    }
                }
                CardType {
                    u: look.u
                    width: parent.width
                    height: parent.height
                    size: strip.on ? 58 : 43
                    horizontalAlignment: Text.AlignHCenter
                    text: strip.number
                    color: "white"
                    font.family: "Oswald"
                    font.weight: Font.DemiBold
                }
            }
        }
        component Other: CardLine {
            card: look.card
            x: look.at(138)
            width: look.at(704)
            height: parent.height
            size: look.pt(36)
            smallest: 0.62
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            wrapMode: Text.Wrap
            maximumLineCount: 2
            lineHeight: 0.84
            font.family: "Oswald"
            font.weight: Font.Medium
        }

        Strip {
            y: look.at(22)
            height: look.at(122)
            number: "B4"

            Other {
                by: -1
                color: "#6a6259"
            }
        }
        Strip {
            y: look.at(426)
            height: look.at(122)
            number: "B6"

            Other {
                by: 1
                color: "#3a3530"
            }
        }
        Strip {
            y: look.at(168)
            height: look.at(234)
            number: "B5"
            on: true

            Rectangle {
                x: look.at(138)
                y: look.at(170)
                width: look.at(704)
                height: look.px(2.5)
                color: look.tab
            }
            CardType {
                u: look.u
                x: look.at(138)
                width: look.at(704)
                down: 181
                tall: 42
                size: 27
                horizontalAlignment: Text.AlignHCenter
                text: look.both
                color: "#4b453f"
                font.family: "Oswald"
            }
        }
    }

    // --- the record and the keys -----------------------------------------------

    Item {
        x: look.at(52)
        y: look.at(634)
        width: look.at(156)
        height: width

        CardEdge {
            anchors.fill: parent
            radius: width / 2
            outside: true
            blur: 9 * look.u
            down: 4 * look.u
            tone: Qt.rgba(0.08, 0.1, 0.14, 0.7)
        }
        ShaderEffect {
            anchors.fill: parent

            readonly property size size: Qt.size(width, height)
            property real inner: 0.4
            property color tone: "#96aac8"

            fragmentShader: "qrc:/lw/view/card_disc.frag.qsb"
        }
        CardCover {
            anchors.centerIn: parent
            width: look.at(62)
            height: width
            radius: width / 2
            detail: 2
            rotation: look.turn
            art: look.art
            colour: look.base
        }
        Rectangle {
            anchors.centerIn: parent
            width: look.at(8)
            height: width
            radius: width / 2
            color: "#101114"
        }
    }

    Repeater {
        model: ["A", "B", "C", "D", "4", "5", "6", "7"]

        Item {
            id: key

            required property int index
            required property string modelData
            readonly property bool down: key.modelData === "B" || key.modelData === "5"

            x: look.at(262 + key.index * 80 + (key.index > 3 ? 42 : 0))
            y: look.at(key.down ? 678 : 674)
            width: look.at(62)
            height: look.at(70)

            CardEdge {
                anchors.fill: parent
                radius: look.at(9)
                outside: true
                blur: (key.down ? 24 : 9) * look.u
                down: (key.down ? 0 : 8) * look.u
                tone: key.down ? Qt.rgba(1, 0.77, 0.24, 0.85) : Qt.rgba(0.08, 0.1, 0.14, 0.5)
            }
            // The key's side, under its face.
            Rectangle {
                y: look.at(key.down ? 1 : 5)
                width: parent.width
                height: parent.height
                radius: look.at(9)
                color: key.down ? "#a87a14" : "#a99c83"
            }
            Rectangle {
                anchors.fill: parent
                radius: look.at(9)
                gradient: Gradient {
                    GradientStop { position: 0.0; color: key.down ? "#ffe28a" : "#fffdf6" }
                    GradientStop { position: 1.0; color: key.down ? "#ffc53d" : "#e6dcc6" }
                }
            }
            CardType {
                u: look.u
                width: parent.width
                height: parent.height
                size: 34
                horizontalAlignment: Text.AlignHCenter
                text: key.modelData
                color: key.down ? "#4a1712" : "#2a2521"
                font.family: "Oswald"
                font.weight: Font.DemiBold
            }
        }
    }

    // The front's own edge, rolled over: lit along the top, dark at the foot.
    CardEdge {
        anchors.fill: parent
        radius: look.at(34)
        blur: 5 * look.u
        down: -3 * look.u
        tone: Qt.rgba(0.12, 0.14, 0.19, 0.6)
    }
    CardEdge {
        anchors.fill: parent
        radius: look.at(34)
        blur: 3 * look.u
        down: 2 * look.u
        tone: Qt.rgba(1, 1, 1, 0.85)
    }
}
