import QtQuick

// Deck: a hi-fi faceplate, wide and editorial. A long plate of dark brushed
// metal with the words set across most of it in a light, wide face, and the
// receiver in the details: engraved small capitals, a pair of level meters
// in amber lamps, and the tuning scale along the foot made the song's
// timeline, a red pointer at where it is.
//
// Drawn on a plate of 1320 by 460 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1320

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.3

    readonly property color engraved: "#9a958c"
    readonly property color amber: look.card !== null ? look.card.keyed("#ffb25a", false) : "#ffb25a"
    readonly property color red: "#ff4a32"
    readonly property string face: "Bahnschrift"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    CardLevel {
        id: level
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
    }

    // The two channels differ a little, as two channels do: the right leans
    // on the highs, the left on the lows.
    readonly property real leftLevel: look.playing && look.card.rhythm !== null && look.card.rhythm.active
                                 ? Math.min(1, level.value * (0.92 + 0.2 * look.card.rhythm.bass)) : level.value
    readonly property real rightLevel: look.playing && look.card.rhythm !== null && look.card.rhythm.active
                                  ? Math.min(1, level.value * (0.86 + 0.3 * look.card.rhythm.treble)) : level.value

    // --- the plate -------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#2b2c30" }
            GradientStop { position: 0.5; color: "#1f2023" }
            GradientStop { position: 1.0; color: "#17181a" }
        }
    }

    // Brushing: fine level lines, a little lighter and darker by turns, never
    // closer than three pixels or they read as a flat grey.
    Repeater {
        id: brush

        readonly property real pitch: Math.max(3, Math.round(look.px(4)))

        model: Math.floor(look.h / brush.pitch)
        Rectangle {
            required property int index
            readonly property real r: Math.abs(Math.sin(index * 91.17) * 4375.85) % 1
            x: look.px(6)
            width: look.w - look.px(12)
            y: index * brush.pitch + 2
            height: 1
            color: r > 0.5 ? Qt.rgba(1, 1, 1, 0.016 + 0.02 * r) : Qt.rgba(0, 0, 0, 0.05 * r)
        }
    }
    Rectangle {
        x: look.px(10)
        width: look.w - look.px(20)
        y: 1
        height: 1
        color: Qt.rgba(1, 1, 1, 0.25)
    }

    // --- the header, engraved --------------------------------------------------

    Text {
        id: now

        x: look.px(56)
        y: look.px(36)
        text: "NOW PLAYING"
        color: look.amber
        font.family: look.face
        font.pixelSize: look.px(14)
        font.letterSpacing: look.px(5)
        font.weight: Font.DemiBold
    }
    Text {
        x: now.x + now.width + look.px(28)
        y: look.px(36)
        width: look.w - x - look.px(220)
        text: look.card === null ? ""
              : (look.card.title + (look.card.artist !== "" ? "   ·   " + look.card.artist : "")).toUpperCase()
        elide: Text.ElideRight
        color: look.engraved
        font.family: look.face
        font.pixelSize: look.px(14)
        font.letterSpacing: look.px(5)
    }

    // The power lamp, lit while the music plays.
    Item {
        anchors.right: parent.right
        anchors.rightMargin: look.px(56)
        y: look.px(34)
        width: power.width + look.px(20)
        height: look.px(18)

        Rectangle {
            x: look.px(-4)
            y: look.px(2)
            width: look.px(17)
            height: width
            radius: width / 2
            color: look.red
            opacity: look.playing ? 0.25 : 0
        }
        Rectangle {
            y: look.px(6)
            width: look.px(9)
            height: width
            radius: width / 2
            color: look.playing ? look.red : "#5a2a22"
        }
        Text {
            id: power
            anchors.right: parent.right
            text: "POWER"
            color: look.engraved
            font.family: look.face
            font.pixelSize: look.px(13)
            font.letterSpacing: look.px(4)
        }
    }

    Rectangle {
        x: look.px(56)
        y: look.px(70)
        width: look.w - look.px(112)
        height: 1
        color: Qt.rgba(0, 0, 0, 0.6)
    }
    Rectangle {
        x: look.px(56)
        y: look.px(70) + 1
        width: look.w - look.px(112)
        height: 1
        color: Qt.rgba(1, 1, 1, 0.07)
    }

    // --- the meters ------------------------------------------------------------

    Item {
        id: meters

        x: look.w - look.px(56 + 270)
        y: look.px(100)
        width: look.px(270)
        height: look.px(150)

        Rectangle {
            anchors.fill: parent
            radius: look.px(6)
            color: "#0c0c0d"
            border.color: Qt.rgba(1, 1, 1, 0.06)
        }

        Repeater {
            model: 2
            Item {
                required property int index
                readonly property real value: index === 0 ? look.leftLevel : look.rightLevel

                x: look.px(18)
                y: look.px(28 + index * 46)
                width: look.px(234)
                height: look.px(22)

                Text {
                    y: look.px(1)
                    text: index === 0 ? "L" : "R"
                    color: look.engraved
                    font.family: look.face
                    font.pixelSize: look.px(15)
                }
                Row {
                    x: look.px(24)
                    spacing: look.px(3)

                    Repeater {
                        model: 20
                        Rectangle {
                            required property int index
                            readonly property bool on: index < Math.round(parent.parent.value * 20)
                            width: look.px(7.6)
                            height: look.px(18)
                            radius: 1
                            color: index >= 16 ? (on ? look.red : "#3a1612")
                                               : (on ? look.amber : "#2b2116")
                        }
                    }
                }
            }
        }

        Row {
            x: look.px(42)
            y: look.px(118)
            Repeater {
                model: ["-20", "-10", "-5", "-3", "0", "+3"]
                Text {
                    required property string modelData
                    width: look.px(36)
                    text: modelData
                    color: look.engraved
                    font.family: look.face
                    font.pixelSize: look.px(11)
                }
            }
        }
    }

    // --- the scale, as the song's timeline -------------------------------------

    Item {
        id: ruler

        readonly property real inset: look.px(24)
        readonly property real run: ruler.width - ruler.inset * 2

        x: look.px(56)
        y: look.px(350)
        width: look.w - look.px(112)
        height: look.px(70)

        Rectangle {
            anchors.fill: parent
            radius: look.px(6)
            color: "#0d0e10"
            border.color: Qt.rgba(1, 1, 1, 0.05)
        }
        // A warm backlight behind the glass.
        Rectangle {
            anchors.fill: parent
            radius: look.px(6)
            opacity: 0.18
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop { position: 0.5; color: look.amber }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        Repeater {
            model: 61
            Rectangle {
                required property int index
                x: ruler.inset + index * ruler.run / 60
                y: index % 12 === 0 ? look.px(12) : look.px(22)
                width: Math.max(1, look.px(1.5))
                height: index % 12 === 0 ? look.px(24) : (index % 6 === 0 ? look.px(14) : look.px(8))
                color: index / 60 <= look.progress ? look.amber : Qt.rgba(1, 0.85, 0.6, 0.35)
            }
        }
        Repeater {
            model: ["0", "20", "40", "60", "80", "100%"]
            Text {
                required property string modelData
                required property int index
                x: ruler.inset + index * ruler.run / 5 - (index === 5 ? width - look.px(8) : width / 2)
                y: look.px(44)
                text: modelData
                color: Qt.rgba(1, 0.85, 0.6, 0.6)
                font.family: look.face
                font.pixelSize: look.px(12)
            }
        }

        // The pointer, with its glow.
        Rectangle {
            x: ruler.inset + ruler.run * look.progress - width / 2
            y: look.px(4)
            width: look.px(11)
            height: look.px(62)
            radius: width / 2
            color: look.red
            opacity: 0.18
        }
        Rectangle {
            x: ruler.inset + ruler.run * look.progress - width / 2
            y: look.px(6)
            width: Math.max(2, look.px(3))
            height: look.px(58)
            radius: 1
            color: look.red
        }
    }
}
