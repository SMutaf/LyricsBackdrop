import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs

// A collectible trading card, 63 by 88 mm, with a holographic foil border.
//
// The foil shifts as if the card were being tipped in the hand, slowly on
// its own and a little further on the bass, and glints here and there. Inside
// it the card is laid out the way such cards are: a name bar with the song
// and a card number, the cover in a window framed in foil, a strip with the
// singer, a pale text box with the words in it, and a foot with where in the
// song this is and the card's rarity.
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
        duration: 24000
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

    // The bass, eased, so a beat leans the card a little rather than jolting
    // the light across it.
    property real softBass: look.bass
    Behavior on softBass {
        NumberAnimation { duration: 700; easing.type: Easing.OutQuad }
    }

    readonly property real tilt: 0.55 * Math.sin(look.sway) + 0.15 * look.softBass

    component Foil: ShaderEffect {
        property real strength: 0.6
        readonly property size size: Qt.size(width, height)
        readonly property real tilt: look.tilt
        readonly property real time: look.seconds

        fragmentShader: "qrc:/lw/view/holo_foil.frag.qsb"
    }

    Foil {
        anchors.fill: parent
        strength: 0.62
    }

    // The card's face, inside the foil border.
    Rectangle {
        x: look.w * 0.045
        y: look.w * 0.045
        width: look.w * 0.91
        height: look.h - look.w * 0.09
        radius: look.w * 0.02
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.darker(look.base, 1.5) }
            GradientStop { position: 1.0; color: Qt.darker(look.base, 2.6) }
        }
    }

    // The name bar.
    Text {
        x: look.w * 0.09
        width: look.w * 0.6
        y: look.w * 0.075
        height: look.w * 0.08
        verticalAlignment: Text.AlignVCenter
        text: look.title
        elide: Text.ElideRight
        color: "#ffffff"
        font.family: "Georgia"
        font.bold: true
        font.pixelSize: Math.round(look.w * 0.056)
    }

    Text {
        x: look.w * 0.6
        width: look.w * 0.31
        y: look.w * 0.075
        height: look.w * 0.08
        horizontalAlignment: Text.AlignRight
        verticalAlignment: Text.AlignVCenter
        text: "No. " + String(look.number).padStart(3, "0")
        color: Qt.rgba(1, 1, 1, 0.7)
        font.family: "Georgia"
        font.italic: true
        font.pixelSize: Math.round(look.w * 0.036)
    }

    // The cover's window, framed in foil.
    Foil {
        x: look.w * 0.085
        y: look.w * 0.17
        width: look.w * 0.83
        height: look.w * 0.56
        strength: 0.75
    }

    Item {
        id: art

        x: look.w * 0.097
        y: look.w * 0.182
        width: look.w * 0.806
        height: look.w * 0.536
        clip: true

        CardCover {
            width: parent.width
            height: width
            y: (parent.height - height) * 0.45

            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }

        // A little of the foil over the picture too, the way a holo card's
        // art shimmers.
        Foil {
            anchors.fill: parent
            strength: 1.0
            opacity: 0.14
        }
    }

    // The strip with the singer.
    Rectangle {
        x: look.w * 0.085
        y: look.w * 0.75
        width: look.w * 0.83
        height: look.w * 0.07
        color: "#e6dbc0"

        Text {
            x: look.w * 0.025
            width: parent.width - look.w * 0.05
            anchors.verticalCenter: parent.verticalCenter
            text: look.card !== null ? look.card.artist : ""
            elide: Text.ElideRight
            color: "#3b2f1d"
            font.family: "Georgia"
            font.italic: true
            font.pixelSize: Math.round(look.w * 0.036)
        }
    }

    // The text box.
    Rectangle {
        x: look.w * 0.085
        y: look.w * 0.84
        width: look.w * 0.83
        height: look.w * 0.4
        color: "#f3ecdb"
        border.width: Math.max(1, Math.round(look.w * 0.004))
        border.color: "#bfae86"
    }

    // The foot.
    Text {
        x: look.w * 0.09
        y: look.h - look.w * 0.115
        text: look.card !== null && look.card.lineCount > 0
              ? "LINE " + String(look.card.lineNumber).padStart(2, "0") + "/" + look.card.lineCount : ""
        color: Qt.rgba(1, 1, 1, 0.75)
        font.family: "Bahnschrift"
        font.pixelSize: Math.round(look.w * 0.03)
        font.letterSpacing: look.w * 0.002
    }

    Text {
        anchors.right: parent.right
        anchors.rightMargin: look.w * 0.09
        y: look.h - look.w * 0.12
        text: "★ HOLO"
        color: "#f2d27a"
        font.family: "Segoe UI Symbol"
        font.pixelSize: Math.round(look.w * 0.032)
    }

    // --- the light on it -------------------------------------------------------
    //
    // A card under a lamp: as it tips, the lamp's reflection slides across
    // its glossy face the other way. Three layers of it, all white and all
    // following the same tilt: a broad soft glow where the lamp is, a small
    // hot spot in the middle of that glow, and a long faint streak across
    // the card where the light skims the laminate. And the more it is
    // tipped, the brighter its edge, as a glossy surface is at a glancing
    // angle.

    // Where the lamp's reflection falls, in parts of the card.
    readonly property real glareX: 0.5 - 0.55 * look.tilt
    readonly property real glareY: 0.22 + 0.12 * Math.cos(look.sway)

    Shape {
        anchors.fill: parent
        opacity: look.playing ? 1 : 0.55

        Behavior on opacity {
            NumberAnimation { duration: 800 }
        }

        // The broad glow.
        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: look.w * look.glareX
                centerY: look.h * look.glareY
                centerRadius: look.w * 0.75
                focalX: centerX
                focalY: centerY
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.26) }
                GradientStop { position: 0.35; color: Qt.rgba(1, 1, 1, 0.1) }
                GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0) }
            }

            PathRectangle { width: look.w; height: look.h }
        }

        // The hot spot.
        ShapePath {
            strokeWidth: -1
            fillGradient: RadialGradient {
                centerX: look.w * look.glareX
                centerY: look.h * look.glareY
                centerRadius: look.w * 0.16
                focalX: centerX
                focalY: centerY
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.3 + 0.12 * look.softBass) }
                GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0) }
            }

            PathRectangle { width: look.w; height: look.h }
        }

        // The streak, slanting across the card through the reflection.
        ShapePath {
            strokeWidth: -1
            fillGradient: LinearGradient {
                x1: look.w * (look.glareX - 0.55)
                y1: look.h * (look.glareY - 0.3)
                x2: look.w * (look.glareX + 0.55)
                y2: look.h * (look.glareY + 0.3)
                GradientStop { position: 0.38; color: Qt.rgba(1, 1, 1, 0) }
                GradientStop { position: 0.47; color: Qt.rgba(1, 1, 1, 0.1) }
                GradientStop { position: 0.5; color: Qt.rgba(1, 1, 1, 0.2) }
                GradientStop { position: 0.53; color: Qt.rgba(1, 1, 1, 0.1) }
                GradientStop { position: 0.62; color: Qt.rgba(1, 1, 1, 0) }
            }

            PathRectangle { width: look.w; height: look.h }
        }
    }

    // The edge, catching the light at a glancing angle.
    Rectangle {
        anchors.fill: parent
        radius: Math.round(look.w * 0.045)
        color: "transparent"
        border.width: Math.max(1, Math.round(look.w * 0.004))
        border.color: Qt.rgba(1, 1, 1, 0.12 + 0.4 * Math.min(1, Math.abs(look.tilt)))
    }
}
