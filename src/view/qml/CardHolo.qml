import QtQuick
import QtQuick.Shapes
import QtQuick.Effects

import "card_specs.js" as Specs

// A collectible trading card, 63 by 88 mm, of the rarest, full-art kind.
//
// The cover fills the whole card inside a thin gold frame. Over it runs an
// etched foil, fine rings and specks pressed into the surface, which throws
// a rainbow where the light catches it; the rainbow and one broad glare
// shift as if the card were being tipped in the hand, slowly on their own
// and a little further on the bass. The song's name sits on a plate of dark
// glass at the top, the words on frosted glass at the foot, and under that
// the singer, where in the song this is, and the card's rarity in gold.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property var rhythm: look.card !== null ? look.card.rhythm : null
    readonly property real bass: look.rhythm !== null && look.rhythm.active ? look.rhythm.bass : 0
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"
    readonly property string title: look.card !== null ? look.card.title : ""

    // The card's number, from the song's name.
    readonly property int number: {
        let n = 3;
        for (let i = 0; i < look.title.length; ++i) {
            n = (n * 29 + look.title.charCodeAt(i)) % 997;
        }
        return n + 1;
    }

    // Tipping, slowly, back and forth.
    property real sway: 0
    NumberAnimation on sway {
        running: look.playing
        from: 0
        to: Math.PI * 2
        duration: 9000
        loops: Animation.Infinite
    }

    property real seconds: 0
    NumberAnimation on seconds {
        running: look.playing
        from: 0
        to: 600
        duration: 600000
        loops: Animation.Infinite
    }

    readonly property real tilt: 0.55 * Math.sin(look.sway) + 0.35 * look.bass

    // How wide the gold frame is.
    readonly property real rim: look.w * 0.025

    // The frosted panel the words are set on.
    readonly property rect panel: Qt.rect(look.w * 0.05, look.w * 0.932, look.w * 0.9, look.w * 0.332)

    // --- the gold frame ----------------------------------------------------

    Shape {
        anchors.fill: parent

        ShapePath {
            strokeWidth: -1
            fillGradient: LinearGradient {
                // The bright bands slide along the gold as the card tips.
                x1: look.w * (look.tilt * 0.3)
                y1: 0
                x2: look.w * (1 + look.tilt * 0.3)
                y2: look.h
                GradientStop { position: 0.0; color: "#fff1b8" }
                GradientStop { position: 0.18; color: "#c9962f" }
                GradientStop { position: 0.35; color: "#fbe7a1" }
                GradientStop { position: 0.55; color: "#a8741c" }
                GradientStop { position: 0.75; color: "#f6dc8a" }
                GradientStop { position: 1.0; color: "#8f5f12" }
            }

            PathRectangle { width: look.w; height: look.h }
        }
    }

    // --- the full art --------------------------------------------------------

    Item {
        id: art

        x: look.rim
        y: look.rim
        width: look.w - look.rim * 2
        height: look.h - look.rim * 2
        clip: true

        CardCover {
            width: Math.max(art.width, art.height)
            height: width
            x: (art.width - width) / 2
            y: (art.height - height) / 2

            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }

        // The etching: fine rings round a point off the top left, and specks.
        Canvas {
            id: etch

            anchors.fill: parent
            visible: false
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                const c = getContext("2d");
                c.reset();
                const k = width / 532;
                c.strokeStyle = "white";
                c.lineWidth = Math.max(0.8, k);
                for (let r = 8 * k; r < 1400 * k; r += 7 * k) {
                    c.globalAlpha = 0.35 + 0.65 * Math.abs(Math.sin(r / (37 * k)));
                    c.beginPath();
                    c.arc(-80 * k, -60 * k, r, 0, Math.PI * 2);
                    c.stroke();
                }
                c.globalAlpha = 1;
                c.fillStyle = "white";
                let s = 1234;
                const rnd = function () {
                    s = (s * 16807) % 2147483647;
                    return (s - 1) / 2147483646;
                };
                for (let i = 0; i < 260; ++i) {
                    const size = rnd() * 2.4 * k;
                    c.fillRect(rnd() * width, rnd() * height, size, size);
                }
            }
        }

        // The rainbow the foil throws, moving as the card tips.
        ShaderEffect {
            id: foil

            readonly property size size: Qt.size(width, height)
            readonly property real tilt: look.tilt
            readonly property real time: look.seconds
            readonly property real strength: 1.0

            anchors.fill: parent
            visible: false
            fragmentShader: "qrc:/lw/view/holo_foil.frag.qsb"
        }

        MultiEffect {
            anchors.fill: parent
            source: ShaderEffectSource {
                sourceItem: foil
                live: true
            }
            maskEnabled: true
            maskSource: ShaderEffectSource {
                sourceItem: etch
            }
            opacity: 0.45
        }

        // The light across it: one broad diagonal glare.
        Shape {
            anchors.fill: parent

            ShapePath {
                strokeWidth: -1
                fillGradient: LinearGradient {
                    x1: art.width * (0.1 + look.tilt * 0.35)
                    y1: 0
                    x2: art.width * (0.75 + look.tilt * 0.35)
                    y2: art.height
                    GradientStop { position: 0.3; color: Qt.rgba(1, 1, 1, 0) }
                    GradientStop { position: 0.42; color: Qt.rgba(1, 1, 1, 0.26) }
                    GradientStop { position: 0.47; color: Qt.rgba(1, 1, 1, 0.05) }
                    GradientStop { position: 0.55; color: Qt.rgba(1, 1, 1, 0) }
                }

                PathRectangle { width: art.width; height: art.height }
            }
        }

        // The art sits a hair under the gold.
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: Math.max(1, look.w * 0.0035)
            border.color: Qt.rgba(0.35, 0.22, 0.02, 0.8)
        }
    }

    // --- the name plate: dark glass with a lit edge --------------------------

    Rectangle {
        x: look.w * 0.05
        y: look.w * 0.05
        width: look.w * 0.9
        height: look.w * 0.104
        radius: look.w * 0.021
        color: Qt.rgba(0.04, 0.05, 0.09, 0.62)
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.28)

        Text {
            x: look.w * 0.032
            width: parent.width * 0.68
            anchors.verticalCenter: parent.verticalCenter
            text: look.title
            elide: Text.ElideRight
            color: "#ffffff"
            font.family: "Georgia"
            font.bold: true
            font.pixelSize: Math.round(look.w * 0.046)
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: look.w * 0.032
            anchors.verticalCenter: parent.verticalCenter
            text: "No. " + String(look.number).padStart(3, "0")
            color: "#f3d27a"
            font.family: "Georgia"
            font.italic: true
            font.pixelSize: Math.round(look.w * 0.03)
        }
    }

    // --- the frosted panel the words are set on --------------------------------

    Rectangle {
        id: panelShape

        width: look.panel.width
        height: look.panel.height
        radius: look.w * 0.025
        visible: false
    }

    // What lies under the panel: the cover again, cut to the panel, to be
    // blurred as frosted glass blurs what is behind it.
    Item {
        id: under

        width: look.panel.width
        height: look.panel.height
        clip: true
        visible: false

        CardCover {
            width: Math.max(art.width, art.height)
            height: width
            x: art.x + (art.width - width) / 2 - look.panel.x
            y: art.y + (art.height - height) / 2 - look.panel.y

            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }
    }

    MultiEffect {
        x: look.panel.x
        y: look.panel.y
        width: look.panel.width
        height: look.panel.height
        source: under
        blurEnabled: true
        blur: 1.0
        blurMax: 48
        brightness: 0.05
        saturation: 0.2
        autoPaddingEnabled: false
        maskEnabled: true
        maskSource: ShaderEffectSource {
            sourceItem: panelShape
        }
    }

    Rectangle {
        x: look.panel.x
        y: look.panel.y
        width: look.panel.width
        height: look.panel.height
        radius: look.w * 0.025
        color: Qt.rgba(0.05, 0.04, 0.1, 0.28)
        border.width: 1
        border.color: Qt.rgba(1, 1, 1, 0.3)
    }

    // --- the foot ----------------------------------------------------------

    Text {
        x: look.w * 0.054
        width: look.w * 0.7
        y: look.h - look.w * 0.107
        text: look.card !== null ? look.card.artist : ""
        elide: Text.ElideRight
        color: "#ffffff"
        font.family: "Georgia"
        font.italic: true
        font.pixelSize: Math.round(look.w * 0.03)
        style: Text.Raised
        styleColor: Qt.rgba(0, 0, 0, 0.5)
    }

    Text {
        x: look.w * 0.054
        y: look.h - look.w * 0.068
        text: look.card !== null && look.card.lineCount > 0
              ? "LINE " + String(look.card.lineNumber).padStart(2, "0") + "/"
                + String(look.card.lineCount).padStart(2, "0") : ""
        color: Qt.rgba(1, 1, 1, 0.75)
        font.family: "Bahnschrift"
        font.pixelSize: Math.round(look.w * 0.021)
        font.letterSpacing: look.w * 0.0036
        style: Text.Raised
        styleColor: Qt.rgba(0, 0, 0, 0.4)
    }

    Text {
        anchors.right: parent.right
        anchors.rightMargin: look.w * 0.054
        y: look.h - look.w * 0.1
        text: "★★"
        color: "#ffd86b"
        font.family: "Segoe UI Symbol"
        font.pixelSize: Math.round(look.w * 0.046)
        style: Text.Raised
        styleColor: "#7a4f0a"
    }
}
