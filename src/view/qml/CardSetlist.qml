import QtQuick
import QtQuick.Shapes

// Setlist: the sheet a band tapes to the stage floor by the monitors, so
// that whoever is playing can look down and see what comes next. Plain
// printer paper, folded once to fit a back pocket, held down by strips of
// black cloth tape; the band's name and the night written across the top in
// marker, the cover taped on as a little photograph, and the song's words
// written down it in the same marker, the line being sung the dark one.
// What a night on a stage leaves on it: a boot's tread, a cup's ring.
//
// Drawn on a sheet of 720 by 1000 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 720

    readonly property string marker: "Caveat Brush"
    readonly property color ink: "#161514"
    readonly property color red: "#b8261d"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    // The same few marks on every sheet, but not in a pattern the eye
    // catches: a small generator seeded by the mark's number.
    function noise(i) {
        const x = Math.sin(i * 127.1 + 311.7) * 43758.5453;
        return x - Math.floor(x);
    }

    // --- the paper -------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#fbfaf6" }
            GradientStop { position: 0.55; color: "#f4f2ec" }
            GradientStop { position: 1.0; color: "#ecE9e1" }
        }
    }

    // The fold, across the middle: a crease, lit along its top and in
    // shadow under it.
    Rectangle {
        y: look.h * 0.5 - look.px(10)
        width: look.w
        height: look.px(10)
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0) }
            GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.55) }
        }
    }
    Rectangle {
        y: look.h * 0.5
        width: look.w
        height: look.px(18)
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.07) }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0) }
        }
    }

    // A boot's tread, half on the sheet near its foot: short bars across a
    // sole's outline, in the grey of a stage floor's dust.
    Item {
        x: look.px(40)
        y: look.h - look.px(250)
        width: look.px(190)
        height: look.px(330)
        rotation: -24
        opacity: 0.09

        Repeater {
            model: 15
            Rectangle {
                required property int index
                readonly property real across: 1 - Math.pow((index - 6) / 8.5, 2) * 0.5
                x: (parent.width - width) / 2 + (look.noise(index) - 0.5) * look.px(6)
                y: index * look.px(21)
                width: parent.width * 0.86 * across
                height: look.px(11)
                radius: look.px(3)
                color: "#3a3631"
            }
        }
    }

    // A cup's ring, where a drink was set down on it.
    Rectangle {
        x: look.w - look.px(250)
        y: look.h - look.px(225)
        width: look.px(190)
        height: width
        radius: width / 2
        color: "transparent"
        border.width: look.px(7)
        border.color: Qt.rgba(0.48, 0.33, 0.18, 0.11)
    }
    Rectangle {
        x: look.w - look.px(244)
        y: look.h - look.px(221)
        width: look.px(186)
        height: width
        radius: width / 2
        color: Qt.rgba(0.55, 0.38, 0.2, 0.035)
        border.width: look.px(2)
        border.color: Qt.rgba(0.48, 0.33, 0.18, 0.08)
    }

    // --- the writing -----------------------------------------------------------

    // The band, across the top in capitals, as large as its name allows.
    Text {
        id: band

        x: look.px(54)
        y: look.px(46)
        width: look.px(460)
        height: look.px(96)

        text: look.card !== null && look.card.artist !== "" ? look.card.artist.toLocaleUpperCase()
                                                            : "TONIGHT"
        color: look.ink
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.round(look.px(30))
        verticalAlignment: Text.AlignBottom
        elide: Text.ElideRight
        font.family: look.marker
        font.pixelSize: Math.round(look.px(92))
    }

    // Underlined twice, quickly.
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: look.ink
            strokeWidth: look.px(5)
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap

            startX: look.px(52); startY: look.px(160)
            PathQuad { x: look.px(500); y: look.px(152); controlX: look.px(280); controlY: look.px(166) }
        }
        ShapePath {
            strokeColor: look.ink
            strokeWidth: look.px(3.5)
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap

            startX: look.px(70); startY: look.px(176)
            PathQuad { x: look.px(470); y: look.px(171); controlX: look.px(260); controlY: look.px(181) }
        }
    }

    // The night, and the song: the one on the list being played now.
    Text {
        x: look.px(56)
        y: look.px(192)
        width: look.px(460)

        text: Qt.formatDate(new Date(), "d MMM yyyy").toLocaleUpperCase()
        color: Qt.rgba(0.09, 0.08, 0.08, 0.7)
        font.family: look.marker
        font.pixelSize: Math.round(look.px(34))
    }

    Text {
        id: song

        x: look.px(56)
        y: look.px(250)
        width: look.px(600)

        text: look.card !== null && look.card.title !== "" ? "★ " + look.card.title : ""
        color: look.red
        elide: Text.ElideRight
        font.family: look.marker
        font.pixelSize: Math.round(look.px(50))
    }

    // A note in the margin at the foot, in the same red.
    Text {
        x: look.px(270)
        y: look.h - look.px(112)

        text: "encore?"
        color: look.red
        rotation: -6
        opacity: 0.9
        font.family: look.marker
        font.pixelSize: Math.round(look.px(44))
    }

    // --- the cover, taped on ---------------------------------------------------

    Item {
        x: look.w - look.px(196)
        y: look.px(40)
        width: look.px(150)
        height: look.px(150)
        rotation: 4

        Rectangle {
            x: look.px(3)
            y: look.px(5)
            width: parent.width
            height: parent.height
            color: Qt.rgba(0, 0, 0, 0.16)
        }

        Rectangle {
            anchors.fill: parent
            color: "#fdfdfb"

            CardCover {
                anchors.fill: parent
                anchors.margins: look.px(7)

                art: look.card !== null ? look.card.artwork : ""
                colour: look.card !== null ? look.card.base : "#888"
            }
        }
    }

    // --- the tape --------------------------------------------------------------

    // A strip of black cloth tape, torn off the roll at both ends: matte,
    // its weave just showing, a little lighter where it lifts off the edge.
    component Gaffer: Item {
        id: gaffer

        property real length: 200
        property real breadth: 58
        property int seed: 0

        width: gaffer.length
        height: gaffer.breadth

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: -1
                fillGradient: LinearGradient {
                    x1: 0; y1: 0
                    x2: 0; y2: gaffer.breadth
                    GradientStop { position: 0.0; color: "#3a3a3c" }
                    GradientStop { position: 0.5; color: "#2a2a2c" }
                    GradientStop { position: 1.0; color: "#202022" }
                }

                // Torn ends: a few teeth across each end.
                startX: look.noise(gaffer.seed) * gaffer.breadth * 0.12
                startY: 0
                PathLine { x: gaffer.length - look.noise(gaffer.seed + 1) * gaffer.breadth * 0.12; y: 0 }
                PathLine { x: gaffer.length - look.noise(gaffer.seed + 2) * gaffer.breadth * 0.2; y: gaffer.breadth * 0.25 }
                PathLine { x: gaffer.length - look.noise(gaffer.seed + 3) * gaffer.breadth * 0.06; y: gaffer.breadth * 0.45 }
                PathLine { x: gaffer.length - look.noise(gaffer.seed + 4) * gaffer.breadth * 0.22; y: gaffer.breadth * 0.7 }
                PathLine { x: gaffer.length - look.noise(gaffer.seed + 5) * gaffer.breadth * 0.08; y: gaffer.breadth }
                PathLine { x: look.noise(gaffer.seed + 6) * gaffer.breadth * 0.1; y: gaffer.breadth }
                PathLine { x: look.noise(gaffer.seed + 7) * gaffer.breadth * 0.22; y: gaffer.breadth * 0.72 }
                PathLine { x: look.noise(gaffer.seed + 8) * gaffer.breadth * 0.05; y: gaffer.breadth * 0.5 }
                PathLine { x: look.noise(gaffer.seed + 9) * gaffer.breadth * 0.2; y: gaffer.breadth * 0.28 }
                PathLine { x: look.noise(gaffer.seed) * gaffer.breadth * 0.12; y: 0 }
            }
        }

        // The weave: fine threads along the strip.
        Repeater {
            model: 9
            Rectangle {
                required property int index
                x: gaffer.breadth * 0.22
                y: gaffer.breadth * (0.1 + index * 0.1)
                width: gaffer.length - gaffer.breadth * 0.44
                height: Math.max(1, gaffer.breadth * 0.018)
                color: Qt.rgba(1, 1, 1, 0.035 + look.noise(gaffer.seed + index * 3) * 0.03)
            }
        }
    }

    Gaffer {
        x: -look.px(86)
        y: look.px(4)
        length: look.px(220)
        breadth: look.px(62)
        rotation: -38
        seed: 3
    }

    Gaffer {
        x: look.w - look.px(205)
        y: look.h - look.px(30)
        length: look.px(250)
        breadth: look.px(62)
        rotation: -8
        seed: 11
    }

    // And a short piece over the photograph's corner.
    Gaffer {
        x: look.w - look.px(118)
        y: look.px(18)
        length: look.px(120)
        breadth: look.px(44)
        rotation: 34
        seed: 21
    }
}
