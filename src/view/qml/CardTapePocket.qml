import QtQuick

// Tape, as a pocket cassette player: a brushed aluminium body; a door of
// dark glass with a cassette behind it in the cover's colour, its reels
// turning while it plays; beside it a green screen with the time, the song
// and the words; and along the foot five keys, the play key held down while
// it plays.
//
// Drawn on a plate of 1040 by 660 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1040

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.35
    readonly property color base: look.card !== null ? look.card.base : "#d9654b"

    readonly property color band: {
        const grey = look.base.hslSaturation < 0.08;
        return Qt.hsla(grey ? 0.03 : look.base.hslHue,
                       grey ? 0.45 : Math.max(0.45, Math.min(0.75, look.base.hslSaturation)),
                       Math.max(0.45, Math.min(0.58, look.base.hslLightness)), 1);
    }
    readonly property color glow: "#9fe2b8"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    readonly property real hubR: 32
    readonly property real leftR: look.hubR + 6 + 18 * (1 - look.progress)
    readonly property real rightR: look.hubR + 6 + 18 * look.progress

    property real turnLeft: 0
    property real turnRight: 0

    FrameAnimation {
        running: look.playing
        onTriggered: {
            const dt = Math.min(0.1, Math.max(0, frameTime));
            look.turnLeft = (look.turnLeft + dt * 2600 / look.leftR) % 360;
            look.turnRight = (look.turnRight + dt * 2600 / look.rightR) % 360;
        }
    }

    // --- the body --------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#e8eaec" }
            GradientStop { position: 1.0; color: "#c4c7cb" }
        }
    }
    // Brushed: fine lines across it.
    Repeater {
        model: 60

        Rectangle {
            required property int index

            y: Math.round(look.h * index / 60)
            width: look.w
            height: 1
            color: index % 2 === 0 ? Qt.rgba(1, 1, 1, 0.18) : Qt.rgba(0, 0, 0, 0.03)
        }
    }
    Rectangle {
        width: look.w
        height: look.px(3)
        color: "#ffffff"
    }
    Rectangle {
        y: look.h - look.px(5)
        width: look.w
        height: look.px(5)
        color: "#a6aaaf"
    }

    // --- the door --------------------------------------------------------------

    Rectangle {
        id: door

        x: look.px(48)
        y: look.px(48)
        width: look.px(600)
        height: look.px(380)
        radius: look.px(28)
        color: "#15191d"
        clip: true

        // The cassette behind it.
        Rectangle {
            id: cassette

            x: look.px(36)
            y: look.px(40)
            width: door.width - look.px(72)
            height: door.height - look.px(80)
            radius: look.px(16)
            color: look.band

            Text {
                x: look.px(28)
                y: look.px(24)
                text: "SIDE A  ·  90"
                color: "#ffffff"
                font.family: "Space Mono"
                font.bold: true
                font.pixelSize: look.px(26)
                font.letterSpacing: look.px(4)
            }

            Rectangle {
                id: window

                x: look.px(100)
                y: look.px(140)
                width: cassette.width - look.px(200)
                height: look.px(108)
                radius: height / 2
                color: "#0c0f12"

                CardReel {
                    x: look.px(54) - width / 2
                    y: look.px(54) - height / 2
                    hub: look.px(look.hubR * 2)
                    pack: look.px(look.leftR * 2)
                    turn: look.turnLeft
                    tape: "#2b201b"
                }
                CardReel {
                    x: window.width - look.px(54) - width / 2
                    y: look.px(54) - height / 2
                    hub: look.px(look.hubR * 2)
                    pack: look.px(look.rightR * 2)
                    turn: look.turnRight
                    tape: "#2b201b"
                }
            }
        }

        // The glass.
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.2) }
                GradientStop { position: 0.4; color: Qt.rgba(1, 1, 1, 0.0) }
            }
        }
        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            color: "transparent"
            border.width: look.px(6)
            border.color: Qt.rgba(0, 0, 0, 0.5)
        }
    }

    // --- the screen ------------------------------------------------------------

    Rectangle {
        x: look.px(672)
        y: look.px(48)
        width: look.px(320)
        height: look.px(380)
        radius: look.px(24)
        color: "#1d2a24"
        border.width: look.px(6)
        border.color: Qt.rgba(0, 0, 0, 0.35)

        Text {
            x: look.px(24)
            y: look.px(22)
            text: (look.playing ? "▶ " : "❚❚ ") + Math.round(look.progress * 100) + "%"
            color: look.glow
            font.family: "Space Mono"
            font.pixelSize: look.px(22)
        }
        Text {
            x: look.px(24)
            y: look.px(70)
            width: parent.width - look.px(48)
            text: look.card !== null ? look.card.title : ""
            color: "#d9ffe6"
            elide: Text.ElideRight
            font.family: "Space Mono"
            font.bold: true
            font.pixelSize: look.px(22)
        }
        Text {
            x: look.px(24)
            y: look.px(102)
            width: parent.width - look.px(48)
            text: look.card !== null ? look.card.artist : ""
            color: look.glow
            opacity: 0.8
            elide: Text.ElideRight
            font.family: "Space Mono"
            font.pixelSize: look.px(20)
        }
        Rectangle {
            x: look.px(24)
            y: look.px(142)
            width: parent.width - look.px(48)
            height: Math.max(1, look.px(2))
            color: look.glow
            opacity: 0.3
        }
    }

    // --- the keys --------------------------------------------------------------

    Row {
        x: look.px(48)
        y: look.px(462)
        spacing: look.px(16)

        Repeater {
            model: ["◀◀", "▶", "❚❚", "▶▶", "▲"]

            Rectangle {
                id: key

                required property int index
                required property string modelData
                readonly property bool down: key.index === 1 && look.playing

                width: Math.floor((look.w - look.px(96) - look.px(16) * 4) / 5)
                height: look.px(140)
                y: key.down ? look.px(5) : 0
                radius: look.px(20)
                gradient: Gradient {
                    GradientStop { position: 0.0; color: key.down ? Qt.lighter(look.band, 1.08) : "#f6f7f8" }
                    GradientStop { position: 1.0; color: key.down ? look.band : "#d3d6d9" }
                }

                // Its side, showing under it while it is up.
                Rectangle {
                    z: -1
                    y: look.px(key.down ? 2 : 7)
                    width: parent.width
                    height: parent.height
                    radius: parent.radius
                    color: key.down ? Qt.darker(look.band, 1.5) : "#9ea3a8"
                }

                Text {
                    anchors.centerIn: parent
                    text: key.modelData
                    color: key.down ? "#ffffff" : "#5a5e63"
                    font.family: "Segoe UI Symbol"
                    font.pixelSize: look.px(30)
                }
            }
        }
    }
}
