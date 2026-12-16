import QtQuick

// Marquee: a theatre's sign over its doors, a white board of black letters
// in a dark frame ringed with bulbs. "Now playing" across the top in red,
// the band under it, and the line being sung set up in letters below the
// rule. While the song plays the bulbs chase round, a few lit brighter at a
// time.
//
// Drawn on a sign of 760 by 420 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 760

    readonly property bool playing: look.card !== null && look.card.spinning

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    property real chase: 0
    FrameAnimation {
        running: look.playing
        onTriggered: look.chase = (look.chase + Math.min(0.1, Math.max(0, frameTime)) * 6) % 3
    }

    // The frame.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#2a2420" }
            GradientStop { position: 1.0; color: "#17130f" }
        }
    }

    // A row of bulbs, every third one a beat ahead.
    component Bulbs: Row {
        id: row

        property real rowY: 0

        x: look.px(30)
        y: row.rowY
        spacing: (look.w - look.px(60) - 17 * look.px(24)) / 16

        Repeater {
            model: 17

            Item {
                required property int index

                readonly property bool bright: !look.playing || Math.floor(look.chase) === index % 3

                width: look.px(24)
                height: width

                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 1.9
                    height: width
                    radius: width / 2
                    color: "#ffb84a"
                    opacity: parent.bright ? 0.22 : 0.06
                }
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: parent.bright ? "#ffe3a3" : "#a3763a"
                    border.width: look.px(2)
                    border.color: "#5a4020"
                }
            }
        }
    }

    Bulbs { rowY: look.px(18) }
    Bulbs { rowY: look.h - look.px(42) }

    // The board.
    Rectangle {
        x: look.px(30)
        y: look.px(60)
        width: look.w - look.px(60)
        height: look.h - look.px(120)
        color: "#f6f1e6"
        border.width: look.px(5)
        border.color: "#0d0d0d"

        Text {
            y: look.px(14)
            width: parent.width
            horizontalAlignment: Text.AlignHCenter
            text: "NOW PLAYING"
            color: "#c2271d"
            font.family: "Monoton"
            font.pixelSize: Math.round(look.px(56))
        }

        Text {
            x: look.px(20)
            y: look.px(100)
            width: parent.width - look.px(40)
            horizontalAlignment: Text.AlignHCenter
            text: look.card !== null && look.card.artist !== "" ? look.card.artist.toLocaleUpperCase() : ""
            color: "#111111"
            elide: Text.ElideRight
            font.family: "Oswald"
            font.weight: Font.Bold
            font.letterSpacing: look.px(5)
            font.pixelSize: Math.round(look.px(36))
        }

        // The rule the letters stand on.
        Rectangle {
            x: look.px(24)
            y: look.px(154)
            width: parent.width - look.px(48)
            height: look.px(4)
            color: "#111111"
        }
    }
}
