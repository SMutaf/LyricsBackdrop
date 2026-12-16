import QtQuick

// Tape: the words written on a cassette's label, the label made large.
// Warm paper, a book serif, and the tape itself kept to the margins -- the
// label's colour band with the side, and along the foot a strip of smoked
// window where the two hubs turn while it plays and the tape runs between
// them, a counter that counts the lines, and a row of level lamps that
// follow the sound.
//
// Drawn on a plate of 1040 by 560 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1040

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"

    readonly property color ink: "#2a2119"
    readonly property color pencil: "#8a7a62"

    // The band, in the album's colour, kept to a printer's ink: never so
    // dark or so pale that the letters on it are lost.
    readonly property color band: {
        const grey = look.base.hslSaturation < 0.08;
        return Qt.hsla(grey ? 0.06 : look.base.hslHue,
                       grey ? 0.35 : Math.max(0.35, Math.min(0.7, look.base.hslSaturation)),
                       Math.max(0.42, Math.min(0.56, look.base.hslLightness)), 1);
    }

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    // The tape runs past the heads at one speed, so a hub turns the faster
    // the less tape is wound on it: in degrees a second, the tape's speed
    // over the pack's diameter.
    readonly property real packLeft: 50
    readonly property real packRight: 46
    readonly property real tapeSpeed: 3400
    property real turnLeft: 0
    property real turnRight: 0
    // How far the tape has run, for the marks drawn along it.
    property real run: 0

    FrameAnimation {
        running: look.playing
        onTriggered: {
            const dt = Math.min(0.1, Math.max(0, frameTime));
            // The tape leaves the left pack and reaches the right one along
            // their undersides, running right: so both turn the other way
            // round to the clock.
            look.turnLeft = (look.turnLeft - dt * look.tapeSpeed / look.packLeft + 360) % 360;
            look.turnRight = (look.turnRight - dt * look.tapeSpeed / look.packRight + 360) % 360;
            look.run = (look.run + dt * 26) % 1000;
        }
    }

    CardLevel {
        id: level
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
    }

    // --- the paper -------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#f3ead6" }
            GradientStop { position: 1.0; color: "#e7dcc3" }
        }
    }

    // Fibre: faint flecks, the same every time.
    Repeater {
        model: 260
        Rectangle {
            required property int index
            readonly property real r1: Math.abs(Math.sin(index * 12.9898) * 43758.5453) % 1
            readonly property real r2: Math.abs(Math.sin(index * 78.233) * 12345.678) % 1
            x: look.px(80) + r1 * (look.w - look.px(110))
            y: look.px(10) + r2 * (look.h - look.px(20))
            width: Math.max(1, Math.round(look.u * (1 + index % 3)))
            height: 1
            color: Qt.rgba(0.35, 0.28, 0.2, 0.07 + 0.05 * (index % 2))
        }
    }

    // --- the band and the side -------------------------------------------------

    Rectangle {
        width: look.px(64)
        height: look.h
        color: look.band

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: look.px(28)
            text: "A"
            color: "#fff7ea"
            font.family: "Georgia"
            font.bold: true
            font.pixelSize: look.px(40)
        }
        Text {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: look.h * 0.22
            rotation: -90
            text: "TYPE I  ·  NORMAL"
            color: Qt.rgba(1, 0.97, 0.92, 0.85)
            font.family: "Consolas"
            font.pixelSize: look.px(13)
            font.letterSpacing: look.px(3)
        }
    }

    // --- the header ------------------------------------------------------------

    Text {
        x: look.px(104)
        y: look.px(34)
        width: look.w - look.px(104) - look.px(240)
        text: look.card !== null ? look.card.title : ""
        elide: Text.ElideRight
        color: look.ink
        font.family: "Georgia"
        font.italic: true
        font.pixelSize: look.px(30)
    }
    Text {
        x: look.px(104)
        y: look.px(80)
        width: look.w - look.px(104) - look.px(44)
        text: look.card !== null ? look.card.artist.toUpperCase() : ""
        elide: Text.ElideRight
        color: look.pencil
        font.family: "Consolas"
        font.pixelSize: look.px(15)
        font.letterSpacing: look.px(4)
    }
    Text {
        anchors.right: parent.right
        anchors.rightMargin: look.px(44)
        y: look.px(44)
        text: "SIDE A"
        color: look.pencil
        font.family: "Consolas"
        font.pixelSize: look.px(15)
        font.letterSpacing: look.px(4)
    }
    Rectangle {
        x: look.px(104)
        y: look.px(118)
        width: look.w - look.px(148)
        height: look.px(2)
        color: Qt.rgba(0.16, 0.12, 0.08, 0.55)
    }

    // The foot of the words' room, ruled lighter.
    Rectangle {
        x: look.px(104)
        y: look.px(424)
        width: look.w - look.px(148)
        height: 1
        color: Qt.rgba(0.16, 0.12, 0.08, 0.18)
    }

    // --- the foot: window, counter and level -----------------------------------

    Item {
        id: foot

        x: look.px(104)
        y: look.px(442)
        width: look.w - look.px(148)
        height: look.px(88)

        Rectangle {
            id: window

            width: look.px(400)
            height: look.px(72)
            y: look.px(4)
            radius: height / 2
            color: "#2d2a28"
            border.color: Qt.rgba(1, 1, 1, 0.08)
            border.width: 1

            Rectangle {
                anchors.fill: parent
                anchors.margins: look.px(2)
                radius: height / 2
                color: "transparent"
                border.color: Qt.rgba(0, 0, 0, 0.5)
                border.width: look.px(2)
            }

            // Tape wound on each hub: the left one full at the start of the
            // song, the right one full at its end.
            Repeater {
                model: 2
                Item {
                    required property int index
                    readonly property real diameter: index === 0 ? look.packLeft : look.packRight

                    width: look.px(72)
                    height: look.px(72)
                    x: index === 0 ? look.px(34) : window.width - look.px(106)

                    Rectangle {
                        anchors.centerIn: parent
                        width: look.px(parent.diameter)
                        height: width
                        radius: width / 2
                        gradient: Gradient {
                            GradientStop { position: 0; color: "#7a5f45" }
                            GradientStop { position: 1; color: "#3c2d20" }
                        }
                        border.color: Qt.rgba(0, 0, 0, 0.35)
                        border.width: 1

                        // The wound layers, faint rings, and a glint on the
                        // tape's edge that turns with the hub.
                        Repeater {
                            model: 3
                            Rectangle {
                                required property int index
                                anchors.centerIn: parent
                                width: parent.width * (0.86 - index * 0.17)
                                height: width
                                radius: width / 2
                                color: "transparent"
                                border.color: Qt.rgba(0, 0, 0, 0.16)
                                border.width: 1
                                visible: width > look.px(32)
                            }
                        }
                        Rectangle {
                            anchors.centerIn: parent
                            width: Math.max(1, look.px(2))
                            height: parent.height * 0.92
                            radius: width / 2
                            rotation: index === 0 ? look.turnLeft : look.turnRight
                            gradient: Gradient {
                                GradientStop { position: 0.0; color: Qt.rgba(1, 0.9, 0.75, 0.22) }
                                GradientStop { position: 0.3; color: "transparent" }
                                GradientStop { position: 0.7; color: "transparent" }
                                GradientStop { position: 1.0; color: Qt.rgba(1, 0.9, 0.75, 0.1) }
                            }
                        }
                    }

                    // The hub, its six teeth turning slowly while it plays.
                    Rectangle {
                        id: hub
                        anchors.centerIn: parent
                        width: look.px(28)
                        height: width
                        radius: width / 2
                        color: "#e9e2d4"
                        border.color: "#b9ae98"

                        Item {
                            id: teeth
                            anchors.fill: parent

                            Repeater {
                                model: 6
                                Rectangle {
                                    required property int index
                                    width: look.px(3)
                                    height: look.px(7)
                                    x: (hub.width - width) / 2
                                    y: look.px(1)
                                    color: "#9b907c"
                                    transform: Rotation {
                                        origin.x: look.px(1.5)
                                        origin.y: hub.height / 2 - look.px(1)
                                        angle: index * 60
                                    }
                                }
                            }

                            rotation: index === 0 ? look.turnLeft : look.turnRight
                        }
                    }
                }
            }

            // The tape between them, read over the heads, and where the song
            // is along it.
            Rectangle {
                x: look.px(70)
                width: window.width - look.px(140)
                y: look.px(60)
                height: look.px(3)
                color: "#6a5240"
            }
            // Splices and wear on the tape, running right as it plays.
            Item {
                x: look.px(70)
                width: window.width - look.px(140)
                y: look.px(60)
                height: look.px(3)
                clip: true

                Repeater {
                    model: 9
                    Rectangle {
                        required property int index
                        readonly property real gap: look.px(37)
                        x: ((index * gap + look.px(look.run)) % (gap * 9)) - gap
                        width: look.px(9)
                        height: parent.height
                        color: Qt.rgba(1, 0.85, 0.65, 0.2)
                    }
                }
            }

        }

        // The counter, counting the lines.
        Row {
            id: counter

            x: window.width + look.px(36)
            y: look.px(18)
            spacing: look.px(3)

            Repeater {
                model: {
                    const n = look.card !== null ? Math.max(0, look.card.lineNumber) : 0;
                    return ("000" + Math.min(999, n)).slice(-3).split("");
                }
                Rectangle {
                    required property string modelData
                    width: look.px(30)
                    height: look.px(42)
                    radius: look.px(3)
                    color: "#262321"

                    Rectangle {
                        anchors.fill: parent
                        radius: parent.radius
                        gradient: Gradient {
                            GradientStop { position: 0; color: Qt.rgba(1, 1, 1, 0.08) }
                            GradientStop { position: 0.5; color: "transparent" }
                            GradientStop { position: 1; color: Qt.rgba(1, 1, 1, 0.06) }
                        }
                    }
                    Text {
                        anchors.centerIn: parent
                        text: parent.modelData
                        color: "#efe5cf"
                        font.family: "Consolas"
                        font.pixelSize: look.px(26)
                    }
                }
            }
        }
        Text {
            x: counter.x
            y: look.px(66)
            text: "LINE"
            color: look.pencil
            font.family: "Consolas"
            font.pixelSize: look.px(11)
            font.letterSpacing: look.px(3)
        }

        // Level: a row of small lamps.
        Row {
            id: lamps

            anchors.right: parent.right
            y: look.px(30)
            spacing: look.px(5)

            Repeater {
                model: 12
                Rectangle {
                    required property int index
                    readonly property bool lit: index < Math.round(level.value * 12)
                    width: look.px(9)
                    height: look.px(18)
                    radius: look.px(2)
                    color: lit ? (index >= 10 ? "#c9462c" : look.band) : Qt.rgba(0.2, 0.15, 0.1, 0.15)
                    opacity: lit ? 0.6 + index * 0.035 : 1
                }
            }
        }
        Text {
            anchors.right: parent.right
            y: look.px(58)
            text: "LEVEL"
            color: look.pencil
            font.family: "Consolas"
            font.pixelSize: look.px(11)
            font.letterSpacing: look.px(3)
        }
    }
}
