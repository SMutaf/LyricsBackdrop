import QtQuick
import QtQuick.Shapes

// A cassette in the cover's own colours, blurred past recognition, with its
// two reels in the window across its top: the tape goes from one pack to the
// other as the song does, so how much is wound on either is how far through it
// is, and the hub with less on it turns the faster. The song and its singer
// stand under the window, and the words under them.
//
// One of three ways to draw the tape card, chosen in its settings: this one, a
// clear cassette (CardTapeClear) and a pocket player (CardTapePocket).
CardPlate {
    id: look

    look: "tape"

    // The packs' radii, in units: the tape is as long whichever it is on, so
    // it is the areas that add up, not the radii.
    readonly property real leftR: Math.sqrt(62 * 62 + (124 * 124 - 62 * 62) * (1 - look.progress))
    readonly property real rightR: Math.sqrt(62 * 62 + (124 * 124 - 62 * 62) * look.progress)

    property real turnLeft: 0.2
    property real turnRight: 0.8

    FrameAnimation {
        running: look.playing
        onTriggered: {
            const dt = Math.min(0.1, Math.max(0, frameTime));
            look.turnLeft = (look.turnLeft + dt * 90 / look.leftR) % (Math.PI * 2);
            look.turnRight = (look.turnRight + dt * 90 / look.rightR) % (Math.PI * 2);
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Qt.darker(look.base, 2.2)
    }
    // The cover read at a handful of pixels and drawn large, smoothed, so only
    // its colours are left. A colour of the user's own takes its place.
    Item {
        anchors.fill: parent
        clip: true

        CardCover {
            readonly property real side: 12

            x: -look.w * 0.08
            y: -look.h * 0.45
            width: side
            height: side
            scale: look.w * 1.16 / side
            transformOrigin: Item.TopLeft
            smooth: true
            art: look.card !== null && look.card.colourMode !== "custom" ? look.art : ""
            colour: look.base
        }
    }
    // Dark enough for white words on any cover, and most at the foot.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0.1, 0.03, 0.08, 0.34) }
            GradientStop { position: 0.34; color: Qt.rgba(0.1, 0.03, 0.08, 0.46) }
            GradientStop { position: 0.55; color: Qt.rgba(0.09, 0.02, 0.07, 0.6) }
            GradientStop { position: 1.0; color: Qt.rgba(0.08, 0.02, 0.06, 0.74) }
        }
    }

    // The window, sunk into the shell.
    Item {
        id: window

        x: look.at(56)
        y: look.at(46)
        width: look.at(988)
        height: look.at(270)

        Rectangle {
            anchors.fill: parent
            anchors.topMargin: look.px(2)
            anchors.bottomMargin: -look.px(1.5)
            radius: height / 2
            color: Qt.rgba(1, 1, 1, 0.2)
        }
        Rectangle {
            anchors.fill: parent
            radius: height / 2
            color: "#120710"
            opacity: 0.68
        }

        // The tape between the packs, along their undersides.
        Item {
            readonly property real x0: 214
            readonly property real x1: 774
            readonly property real y0: 135 + look.leftR
            readonly property real y1: 135 + look.rightR

            x: look.at(x0)
            y: look.at(y0) - look.px(4)
            width: look.at(x1 - x0)
            height: look.px(5)
            transformOrigin: Item.TopLeft
            rotation: Math.atan2(y1 - y0, x1 - x0) * 180 / Math.PI

            Rectangle {
                anchors.fill: parent
                antialiasing: true
                color: "#3a221a"
            }
            Rectangle {
                width: parent.width
                height: look.px(1.2)
                antialiasing: true
                color: Qt.rgba(1, 0.84, 0.75, 0.55)
            }
        }

        component Pack: ShaderEffect {
            id: reel

            property real middle: 0

            x: Math.round((middle - 135) * look.u)
            width: look.at(270)
            height: width

            readonly property size size: Qt.size(width, height)
            property real unit: look.u
            property real pack: 100
            property real turn: 0

            fragmentShader: "qrc:/lw/view/card_pack.frag.qsb"
        }
        Pack {
            middle: 214
            pack: look.leftR
            turn: look.turnLeft
        }
        Pack {
            middle: 774
            pack: look.rightR
            turn: look.turnRight
        }

        CardEdge {
            anchors.fill: parent
            radius: height / 2
            blur: 11 * look.u
            down: 5 * look.u
            tone: Qt.rgba(0, 0, 0, 0.72)
        }
        // The glass over it, the sky in its upper part.
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: -1
                fillGradient: LinearGradient {
                    x1: window.width * 0.5 - window.height * 0.05
                    y1: 0
                    x2: window.width * 0.5 + window.height * 0.05
                    y2: window.height
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.15) }
                    GradientStop { position: 0.40; color: Qt.rgba(1, 1, 1, 0.045) }
                    GradientStop { position: 0.406; color: Qt.rgba(1, 1, 1, 0) }
                    GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0) }
                }
                PathRectangle {
                    width: window.width
                    height: window.height
                    radius: window.height / 2
                }
            }
        }
    }

    // Four screws, each turned its own way.
    Repeater {
        model: [[24, 24, 12], [1050, 24, 74], [24, 670, 38], [1050, 670, 100]]

        Rectangle {
            required property var modelData

            x: look.at(modelData[0])
            y: look.at(modelData[1])
            width: look.at(26)
            height: width
            radius: width / 2
            rotation: modelData[2]
            antialiasing: true
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#cdc1c7" }
                GradientStop { position: 0.6; color: "#7e6c76" }
                GradientStop { position: 1.0; color: "#4b3c46" }
            }
            border.width: 1
            border.color: Qt.rgba(0, 0, 0, 0.3)

            Repeater {
                model: 2
                Rectangle {
                    required property int index

                    anchors.centerIn: parent
                    width: parent.width * 0.62
                    height: Math.max(1, parent.width * 0.12)
                    rotation: index * 90
                    antialiasing: true
                    color: "#33262e"
                }
            }
        }
    }

    CardType {
        id: name

        u: look.u
        x: look.at(62)
        width: Math.min(implicitWidth + 2, look.at(976) - Math.min(look.at(360), singer.implicitWidth))
        down: 338
        tall: 44
        size: 30
        spaced: -0.012
        text: look.title
        color: "white"
        font.weight: Font.Bold
    }
    CardType {
        id: singer

        u: look.u
        x: name.x + name.width + look.at(24)
        width: look.at(1038) - x
        down: 341
        tall: 40
        size: 23
        horizontalAlignment: Text.AlignRight
        text: look.artist
        color: Qt.rgba(1, 1, 1, 0.84)
    }

    Rectangle {
        x: look.at(62)
        y: look.at(668)
        width: look.at(976)
        height: look.px(6)
        radius: height / 2
        color: Qt.rgba(1, 1, 1, 0.24)

        Rectangle {
            width: Math.max(height, parent.width * look.progress)
            height: parent.height
            radius: height / 2
            color: "white"
        }
    }

    // The shell's edge: lit along its top, in shade along its foot.
    CardEdge {
        anchors.fill: parent
        radius: look.at(46)
        blur: 22 * look.u
        down: -8 * look.u
        tone: Qt.rgba(0.08, 0, 0.05, 0.45)
    }
    Rectangle {
        anchors.fill: parent
        radius: look.at(46)
        color: "transparent"
        border.width: look.px(1.4)
        border.color: Qt.rgba(1, 1, 1, 0.2)
    }
}
