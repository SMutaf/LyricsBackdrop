import QtQuick
import QtQuick.Effects

import "card_specs.js" as Specs

// A theatre's sign over its doors: a red housing trimmed in brass, bulbs
// standing all the way round it, "Now playing" in neon tube, and under that a
// board of lit milk glass with rails across it, on which the line being sung
// is put up in black letters, the one to come in red under it, and who is on
// along the foot. While the song plays the bulbs chase round, one in three
// resting at a time.
CardPlate {
    id: look

    look: "marquee"

    property real chase: 0
    FrameAnimation {
        running: look.playing
        onTriggered: look.chase = (look.chase + Math.min(0.1, Math.max(0, frameTime)) * 4) % 3
    }

    CardSheen {
        anchors.fill: parent
        c0: "#5a141e"
        c1: "#3c0c14"
        c2: "#23060b"
        stops: Qt.vector4d(0, 0.5, 1, 1)
    }

    ShaderEffect {
        anchors.fill: parent

        property size units: Qt.size(look.sheet[0], look.sheet[1])
        property real inset: 36
        property size many: Qt.size(24, 13)
        // By whole bulbs, so nothing is drawn again between two steps.
        property real chase: Math.floor(look.chase)
        property real px: 1 / look.u

        fragmentShader: "qrc:/lw/view/card_bulbs.frag.qsb"
    }

    component Trim: Item {
        id: trim

        property real inset: 9
        property real wide: 3
        property real round: 10

        x: look.at(trim.inset)
        y: x
        width: look.w - x * 2
        height: look.h - y * 2

        Rectangle {
            anchors.fill: parent
            anchors.margins: -look.px(1)
            radius: look.at(trim.round) + look.px(1)
            color: "transparent"
            border.width: look.px(trim.wide) + look.px(1) * 2
            border.color: "#5e3a12"
        }
        Rectangle {
            anchors.fill: parent
            radius: look.at(trim.round)
            color: "transparent"
            border.width: look.px(trim.wide)
            border.color: "#d9ab58"
        }
    }
    Trim {}
    Trim {
        inset: 62
        wide: 2
        round: 6
    }

    // The neon.
    Item {
        id: neon

        readonly property real reach: Math.min(1, 34 * look.u / 32)

        x: 0
        y: look.at(74)
        width: look.w
        height: look.at(126)

        Item {
            id: tube

            anchors.fill: parent
            visible: false

            Text {
                anchors.centerIn: parent
                text: "NOW PLAYING"
                color: "#ff5040"
                font.family: "Monoton"
                font.pixelSize: look.pt(92)
            }
        }
        MultiEffect {
            anchors.fill: parent
            source: tube
            blurEnabled: true
            blur: Math.min(1, 40 * look.u / 32)
            blurMax: 32
            brightness: 0.1
            opacity: 0.9
        }
        MultiEffect {
            anchors.fill: parent
            source: tube
            blurEnabled: true
            blur: Math.min(1, 9 * look.u / 32)
            blurMax: 32
            opacity: 0.85
        }
        Text {
            anchors.centerIn: parent
            text: "NOW PLAYING"
            color: "#ff8d7e"
            font.family: "Monoton"
            font.pixelSize: look.pt(92)
        }
    }

    // The board.
    Item {
        id: board

        x: look.at(78)
        y: look.at(214)
        width: look.at(1084)
        height: look.at(428)

        CardEdge {
            anchors.fill: parent
            radius: look.at(8)
            outside: true
            blur: 46 * look.u
            tone: Qt.rgba(1, 0.8, 0.47, 0.42)
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -look.at(9)
            radius: look.at(10)
            color: "#c4954a"
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: -look.at(7)
            radius: look.at(8)
            color: "#17100c"
        }
        CardSheen {
            anchors.fill: parent
            outwards: true
            middle: Qt.point(0.5, 0.46)
            reach: Qt.size(0.75, 0.95)
            stops: Qt.vector4d(0, 0.52, 1, 1)
            c0: "#fffdf3"
            c1: "#fff3d4"
            c2: "#f3d9a2"
        }
        Repeater {
            model: [112, 225, 338]

            Rectangle {
                required property int modelData

                y: look.at(modelData)
                width: board.width
                height: look.px(9)
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(0.47, 0.33, 0.16, 0.6) }
                    GradientStop { position: 0.34; color: Qt.rgba(1, 0.98, 0.91, 0.95) }
                    GradientStop { position: 0.62; color: Qt.rgba(0.84, 0.71, 0.47, 0.75) }
                    GradientStop { position: 1.0; color: Qt.rgba(0.38, 0.25, 0.12, 0.42) }
                }
            }
        }

        CardLine {
            card: look.card
            by: 1
            x: look.at(20)
            y: look.at(233)
            width: look.at(1044)
            height: look.at(106)
            size: look.pt(60)
            smallest: 0.6
            capitals: true
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: "#c4271f"
            font.family: "Oswald"
            font.weight: Font.DemiBold
            font.letterSpacing: 0.012 * look.pt(60)
        }
        CardType {
            u: look.u
            x: look.at(20)
            width: look.at(1044)
            down: 350
            tall: 72
            size: 40
            spaced: 0.02
            horizontalAlignment: Text.AlignHCenter
            text: look.capitals(look.artist === "" ? look.title : look.title === "" ? look.artist
                                : look.artist + ", " + look.title)
            color: "#16110d"
            font.family: "Oswald"
            font.weight: Font.Medium
        }
    }
}
