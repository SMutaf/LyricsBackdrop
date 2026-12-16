import QtQuick
import QtQuick.Shapes

// Cyberpunk, as a netrunner's HUD panel: near black behind scanlines, a thin
// neon edge running from cyan to pink round corners cut away, a header of
// link readouts, the cover in a hexagon with its edge split into pink and
// cyan as if the signal were breaking up, the song's name split the same
// way, the words in white, a segmented spectrum that moves with the song and
// a row of readouts at the foot.
//
// One of three ways to draw the cyberpunk card, chosen in its settings: this
// HUD, a data shard (CardCyberShard) and a neon sign (CardCyberSign).
//
// Drawn on a plate of 1040 by 680 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1040

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.4
    readonly property color cyan: look.card !== null ? look.card.keyed("#00f0ff", false) : "#00f0ff"
    readonly property color pink: "#ff2a9d"
    readonly property real cut: look.card !== null ? look.card.parts.cut : look.h * 0.08

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 24
    }

    // The neon edge: the whole card in the two colours, the panel inside it.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: look.cyan }
            GradientStop { position: 1.0; color: look.pink }
        }
    }
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            id: edge

            readonly property real e: look.px(3)
            readonly property real c: look.cut - e * 0.4

            strokeWidth: -1
            fillGradient: LinearGradient {
                x1: 0; y1: 0; x2: 0; y2: look.h
                GradientStop { position: 0.0; color: "#0c1122" }
                GradientStop { position: 1.0; color: "#06080f" }
            }
            startX: edge.e; startY: edge.e
            PathLine { x: look.w - edge.e - edge.c; y: edge.e }
            PathLine { x: look.w - edge.e; y: edge.e + edge.c }
            PathLine { x: look.w - edge.e; y: look.h - edge.e }
            PathLine { x: edge.e + edge.c; y: look.h - edge.e }
            PathLine { x: edge.e; y: look.h - edge.e - edge.c }
            PathLine { x: edge.e; y: edge.e }
        }
    }

    // Scanlines.
    Repeater {
        model: Math.max(0, Math.floor(look.h / 3))

        Rectangle {
            required property int index

            y: index * 3
            width: look.w
            height: 1
            color: Qt.rgba(1, 1, 1, 0.03)
        }
    }

    // --- the header ------------------------------------------------------------

    Text {
        x: look.px(48)
        y: look.px(26)
        text: (look.playing ? "◢ LINK // ACTIVE" : "◢ LINK // HOLD")
        color: look.cyan
        font.family: "Space Mono"
        font.pixelSize: look.px(20)
        font.letterSpacing: look.px(5)
    }
    Text {
        anchors.right: parent.right
        anchors.rightMargin: look.px(110)
        y: look.px(26)
        text: "CH-07  ·  " + (look.card !== null ? ("000" + Math.max(0, look.card.lineNumber)).slice(-4) : "0000")
        color: look.cyan
        font.family: "Space Mono"
        font.pixelSize: look.px(20)
        font.letterSpacing: look.px(5)
    }

    // --- the cover, in its hexagon ---------------------------------------------

    Item {
        id: hex

        x: look.px(60)
        y: look.px(92)
        width: look.px(300)
        height: look.px(340)

        CardCover {
            anchors.fill: parent
            detail: 2
            art: look.card !== null ? look.card.artwork : ""
            colour: look.card !== null ? look.card.base : "#333"
        }
        // The panel's colour over everything outside the hexagon.
        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: -1
                fillColor: "#0b1020"
                fillRule: ShapePath.OddEvenFill
                startX: -1; startY: -1
                PathLine { x: hex.width + 1; y: -1 }
                PathLine { x: hex.width + 1; y: hex.height + 1 }
                PathLine { x: -1; y: hex.height + 1 }
                PathLine { x: -1; y: -1 }
                PathMove { x: hex.width / 2; y: 0 }
                PathLine { x: hex.width; y: hex.height * 0.25 }
                PathLine { x: hex.width; y: hex.height * 0.75 }
                PathLine { x: hex.width / 2; y: hex.height }
                PathLine { x: 0; y: hex.height * 0.75 }
                PathLine { x: 0; y: hex.height * 0.25 }
                PathLine { x: hex.width / 2; y: 0 }
            }
        }
        // Its edge, split.
        Repeater {
            model: [{ "c": look.cyan, "dx": -3 }, { "c": look.pink, "dx": 3 }]

            Shape {
                required property var modelData

                anchors.fill: parent
                x: look.px(modelData.dx)
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeWidth: look.px(4)
                    strokeColor: modelData.c
                    fillColor: "transparent"
                    joinStyle: ShapePath.MiterJoin
                    startX: hex.width / 2; startY: 0
                    PathLine { x: hex.width; y: hex.height * 0.25 }
                    PathLine { x: hex.width; y: hex.height * 0.75 }
                    PathLine { x: hex.width / 2; y: hex.height }
                    PathLine { x: 0; y: hex.height * 0.75 }
                    PathLine { x: 0; y: hex.height * 0.25 }
                    PathLine { x: hex.width / 2; y: 0 }
                }
            }
        }
    }

    // --- the song --------------------------------------------------------------

    Item {
        x: look.px(416)
        y: look.px(100)
        width: look.w - look.px(470)
        height: look.px(64)

        Repeater {
            model: [{ "c": look.pink, "dx": 3 }, { "c": look.cyan, "dx": -3 }, { "c": "#ffffff", "dx": 0 }]

            Text {
                required property var modelData

                x: look.px(modelData.dx)
                width: parent.width
                text: look.card !== null ? look.card.title.toLocaleUpperCase() : ""
                color: modelData.c
                elide: Text.ElideRight
                font.family: "Oswald"
                font.weight: Font.Bold
                font.pixelSize: look.px(54)
                font.letterSpacing: look.px(1)
            }
        }
    }
    Text {
        x: look.px(416)
        y: look.px(182)
        width: look.w - look.px(470)
        text: "// " + (look.card !== null ? look.card.artist.toLocaleUpperCase() : "")
        color: look.pink
        elide: Text.ElideRight
        font.family: "Space Mono"
        font.pixelSize: look.px(22)
        font.letterSpacing: look.px(6)
    }

    // --- the spectrum ----------------------------------------------------------

    Row {
        x: look.px(60)
        y: look.px(520)
        height: look.px(68)
        spacing: look.px(6)

        Repeater {
            model: 24

            Item {
                required property int index

                width: Math.floor((look.w - look.px(120) - look.px(6) * 23) / 24)
                height: parent.height

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: Math.max(look.px(4), Math.round(parent.height * Math.min(1, 0.1 + 0.9 * bands.at(index))))
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: look.pink }
                        GradientStop { position: 1.0; color: look.cyan }
                    }
                }
            }
        }
    }

    // --- the readouts ----------------------------------------------------------

    Row {
        x: look.px(60)
        y: look.px(616)
        spacing: look.px(80)

        Repeater {
            model: ["SYNC " + (look.progress * 100).toFixed(1) + "%", "NODE 4F:2A:91",
                    "LN " + (look.card !== null ? Math.max(0, look.card.lineNumber) + "/" + Math.max(0, look.card.lineCount) : "0/0")]

            Text {
                required property string modelData

                text: modelData
                color: look.cyan
                opacity: 0.85
                font.family: "Space Mono"
                font.pixelSize: look.px(18)
                font.letterSpacing: look.px(3)
            }
        }
    }
}
