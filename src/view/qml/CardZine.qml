import QtQuick
import QtQuick.Shapes

// A photocopied page of a fanzine, a little crooked: its name in fat black
// letters, half of it left out of a torn scrap of black, the cover run
// through the copier until little but black and white is left of it, torn out
// and taped down, a note typed in the margin and a line scrawled in red
// marker. The words are typed, cut into strips and pasted on.
CardPlate {
    id: look

    look: "zine"

    readonly property color black: "#111110"

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 91
        base: "#f0eee7"
        clouds: 3
        grain: 7
        specks: 22
    }
    // Where the page lay in the crease of the magazine.
    Rectangle {
        width: look.at(30)
        height: look.h
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.4) }
            GradientStop { position: 0.4; color: Qt.rgba(0, 0, 0, 0.13) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // A piece of paper with uneven edges: its corners and a few places along
    // each side, as shares of it.
    component Scrap: Shape {
        id: scrap

        property var edge: []
        property color colour: "black"

        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillColor: scrap.colour

            PathPolyline {
                path: scrap.edge.map(p => Qt.point(p[0] * scrap.width, p[1] * scrap.height))
            }
        }
    }

    CardInk {
        anchors.fill: parent
        unit: look.u
        fine: look.fine
        spread: 0.8
        wear: 1.25

        CardType {
            u: look.u
            x: look.at(34)
            width: look.at(330)
            down: 22
            tall: 112
            size: 98
            spaced: -0.06
            text: "LOUD"
            color: look.black
            font.family: "Archivo Black"
        }
        Item {
            x: look.at(352)
            y: look.at(30)
            width: look.at(258)
            height: look.at(102)
            rotation: -2.4

            Scrap {
                anchors.fill: parent
                colour: look.black
                edge: [[0.01, 0.04], [0.3, 0], [0.62, 0.03], [0.99, 0.01], [1, 0.5], [0.98, 0.97],
                       [0.6, 1], [0.25, 0.97], [0, 1], [0.015, 0.6], [0.01, 0.04]]
            }
            CardType {
                u: look.u
                x: look.at(12)
                width: parent.width - x
                down: -4
                tall: 108
                size: 92
                spaced: -0.05
                text: "ZINE"
                color: "#f3f1ea"
                font.family: "Archivo Black"
            }
        }

        Text {
            x: look.at(464)
            y: look.at(196)
            width: look.at(188)
            height: look.at(312)
            rotation: 1.5
            transformOrigin: Item.TopLeft
            text: look.artist === "" ? look.title : look.title + "\n\nby\n" + look.artist
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 9
            elide: Text.ElideRight
            fontSizeMode: Text.Fit
            minimumPixelSize: look.pt(18)
            lineHeight: 1.24
            color: "#161616"
            font.family: "Special Elite"
            font.pixelSize: look.pt(27)
        }

        CardLine {
            card: look.card
            x: look.at(40)
            y: look.at(772)
            width: look.at(604)
            height: look.at(44)
            size: look.pt(29)
            smallest: 0.7
            verticalAlignment: Text.AlignVCenter
            color: "#4b4a48"
            font.family: "Special Elite"
        }

        Text {
            x: look.w - width - look.at(38)
            y: look.at(808)
            rotation: -6
            text: "play it loud!"
            color: "#d52a26"
            font.family: "Caveat Brush"
            font.pixelSize: look.pt(56)
        }
    }

    Item {
        x: look.at(36)
        y: look.at(150)
        width: look.at(400)
        height: width
        rotation: -1.6

        CardEdge {
            anchors.fill: parent
            anchors.margins: look.px(3)
            outside: true
            blur: look.px(5)
            down: look.px(2)
            tone: Qt.rgba(0, 0, 0, 0.42)
        }
        CardPrint {
            anchors.fill: parent
            art: look.art
            colour: look.base
            unit: look.u
            fine: look.fine
            hard: 1.75
            middle: 0.44
            grain: 58
            push: 1.35
            torn: 7
            ink: "#0e0e0e"
            paper: "#f3f1eb"
        }
    }

    component Tape: Scrap {
        width: look.at(132)
        height: look.at(40)
        colour: Qt.rgba(0.98, 0.95, 0.78, 0.6)
        edge: {
            const path = [];
            for (let i = 0; i <= 8; ++i) {
                path.push([i % 2 === 0 ? 0 : 0.02, i / 8]);
            }
            for (let i = 8; i >= 0; --i) {
                path.push([i % 2 === 0 ? 1 : 0.98, i / 8]);
            }
            path.push(path[0]);
            return path;
        }

        CardSheen {
            anchors.fill: parent
            anchors.leftMargin: parent.width * 0.025
            anchors.rightMargin: parent.width * 0.025
            stops: Qt.vector4d(0, 0.18, 0.8, 1)
            c0: Qt.rgba(1, 1, 1, 0.34)
            c1: Qt.rgba(1, 1, 1, 0.06)
            c2: Qt.rgba(1, 1, 1, 0)
            c3: Qt.rgba(0.3, 0.25, 0.1, 0.2)
        }
    }
    Tape {
        x: look.at(362)
        y: look.at(140)
        rotation: 38
    }
    Tape {
        x: look.at(-20)
        y: look.at(500)
        rotation: 42
    }

    // Its staples.
    Repeater {
        model: [210, 640]

        Rectangle {
            required property real modelData

            x: look.at(9)
            y: look.at(modelData)
            width: look.px(4)
            height: look.at(34)
            radius: width / 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "#777777" }
                GradientStop { position: 0.45; color: "#eeeeee" }
                GradientStop { position: 1.0; color: "#888888" }
            }
        }
    }
}
