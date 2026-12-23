import QtQuick
import QtQuick.Effects

import "card_specs.js" as Specs

// Aura: no frame and no paper, only the cover's own colours, melted.
//
// Two copies of the cover, blown up far past the card and turning slowly
// the opposite ways, are drawn at an eighth of the size and blurred, so that
// what is left of the picture is its colours moving through one another.
// The bass swells them a little. A veil darkens the foot so that white words
// always read. The cover sits small at the top with the song and the singer
// beside it, and a hairline along the foot fills as the song goes.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property var rhythm: look.card !== null ? look.card.rhythm : null
    readonly property real bass: look.rhythm !== null && look.rhythm.active ? look.rhythm.bass : 0
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"

    Rectangle {
        anchors.fill: parent
        color: Qt.darker(look.base, 1.6)
    }

    // The colours, drawn small.
    // A margin wider than the card, so that the blur has colour to draw
    // in from at the edges rather than the dark beyond them.
    Item {
        id: field

        anchors.fill: parent
        anchors.margins: -look.w * 0.15
        visible: false
        layer.enabled: true
        layer.smooth: true
        layer.textureSize: Qt.size(Math.max(8, Math.round(look.w / 8)), Math.max(8, Math.round(look.h / 8)))

        Repeater {
            model: [
                { side: 1.9, x: -0.35, y: -0.2, turn: 1, period: 46000, alpha: 1.0 },
                { side: 1.5, x: 0.15, y: 0.25, turn: -1, period: 61000, alpha: 0.75 }
            ]

            CardCover {
                id: copy

                required property var modelData

                width: look.w * modelData.side
                height: width
                x: look.w * modelData.x
                y: look.h * modelData.y
                opacity: modelData.alpha
                scale: 1.0 + 0.06 * look.bass

                art: look.card !== null ? look.card.artwork : ""
                colour: look.base

                Behavior on scale {
                    NumberAnimation { duration: 180; easing.type: Easing.OutQuad }
                }

                RotationAnimation on rotation {
                    running: look.playing
                    from: copy.modelData.turn > 0 ? 0 : 360
                    to: copy.modelData.turn > 0 ? 360 : 0
                    duration: copy.modelData.period
                    loops: Animation.Infinite
                }
            }
        }
    }

    MultiEffect {
        anchors.fill: field
        source: field
        blurEnabled: true
        blur: 1.0
        blurMax: 48
        saturation: 0.25
    }

    // How pale the cover is, from nought for one that white words read on as it
    // is to one for a white one: its colours, the commonest counting the most.
    readonly property real pale: {
        const colours = look.card !== null && look.card.palette ? look.card.palette : [];
        let sum = 0;
        let weights = 0;
        for (let i = 0, weight = 1; i < colours.length; ++i, weight /= 2) {
            sum += look.card.luminance(Qt.color(colours[i])) * weight;
            weights += weight;
        }
        return weights > 0 ? Math.max(0, Math.min(1, (sum / weights - 0.35) / 0.3)) : 0;
    }

    Rectangle {
        anchors.fill: parent
        visible: look.pale > 0
        color: Qt.rgba(0, 0, 0, 0.46 * look.pale)
    }

    // Darker towards the foot, and a little at the head under the title.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.28) }
            GradientStop { position: 0.22; color: Qt.rgba(0, 0, 0, 0.12) }
            GradientStop { position: 0.6; color: Qt.rgba(0, 0, 0, 0.3) }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.55) }
        }
    }

    CardCover {
        id: thumb

        x: look.w * 0.08
        y: look.w * 0.08
        width: look.w * 0.17
        height: width
        radius: Math.round(width * 0.1)

        art: look.card !== null ? look.card.artwork : ""
        colour: look.base
    }

    Column {
        anchors.left: thumb.right
        anchors.leftMargin: look.w * 0.045
        anchors.right: parent.right
        anchors.rightMargin: look.w * 0.08
        anchors.verticalCenter: thumb.verticalCenter
        spacing: look.w * 0.006

        Text {
            width: parent.width
            text: look.card !== null ? look.card.title : ""
            elide: Text.ElideRight
            color: "#ffffff"
            font.family: "Segoe UI"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.w * 0.05)
        }

        Text {
            width: parent.width
            text: look.card !== null ? look.card.artist : ""
            elide: Text.ElideRight
            color: Qt.rgba(1, 1, 1, 0.66)
            font.family: "Segoe UI"
            font.pixelSize: Math.round(look.w * 0.04)
        }
    }

    // How far through, a hairline along the foot.
    Rectangle {
        x: look.w * 0.08
        y: look.h - look.w * 0.09
        width: look.w * 0.84
        height: Math.max(2, Math.round(look.w * 0.006))
        radius: height / 2
        color: Qt.rgba(1, 1, 1, 0.22)

        Rectangle {
            width: parent.width * (look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0)
            height: parent.height
            radius: parent.radius
            color: Qt.rgba(1, 1, 1, 0.85)
        }
    }
}
