import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs

// Sticky note: a yellow note stuck on a little crooked, a strip of tape
// across its top, the cover pinned to it as a small photograph, the song's
// name written beside it and the words written underneath in pen; its
// bottom corner curling up.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("", look.width, look.height)
    readonly property real w: look.width
    readonly property real h: look.height

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#fff4a8" }
            GradientStop { position: 1.0; color: "#f8e27a" }
        }
    }

    // The curl: the underside of the corner showing.
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillGradient: LinearGradient {
                x1: look.w * 0.88; y1: look.h - look.w * 0.12
                x2: look.w; y2: look.h
                GradientStop { position: 0.0; color: "#e7cf5e" }
                GradientStop { position: 1.0; color: "#f6e692" }
            }

            startX: look.w - look.w * 0.15
            startY: look.h
            PathQuad {
                x: look.w; y: look.h - look.w * 0.15
                controlX: look.w - look.w * 0.03; controlY: look.h - look.w * 0.03
            }
            PathLine { x: look.w; y: look.h }
            PathLine { x: look.w - look.w * 0.15; y: look.h }
        }
    }

    // The photograph.
    Item {
        x: look.p.notePad
        y: look.p.notePad + look.w * 0.02
        width: look.p.notePhoto
        height: look.p.notePhoto
        rotation: 3

        Rectangle {
            x: 2
            y: 3
            width: parent.width
            height: parent.height
            color: Qt.rgba(0, 0, 0, 0.14)
        }

        Rectangle {
            anchors.fill: parent
            color: "#fdfdfb"

            CardCover {
                anchors.fill: parent
                anchors.margins: Math.round(look.w * 0.016)

                art: look.card !== null ? look.card.artwork : ""
                colour: look.card !== null ? look.card.base : "#888"
            }
        }
    }

    // The tape.
    Rectangle {
        x: (look.w - width) / 2
        y: look.w * 0.01
        width: look.w * 0.34
        height: look.w * 0.085
        rotation: -3
        color: Qt.rgba(1, 1, 1, 0.42)
        border.width: 1
        border.color: Qt.rgba(0, 0, 0, 0.05)
    }

    Column {
        x: look.p.notePad + look.p.notePhoto + look.w * 0.06
        y: look.p.notePad + look.w * 0.07
        width: look.w - x - look.p.notePad
        spacing: look.w * 0.01

        Text {
            width: parent.width
            text: look.card !== null ? look.card.title : ""
            color: "#1f3a8a"
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            font.family: "Ink Free"
            font.bold: true
            font.pixelSize: Math.round(look.w * 0.062)
        }

        Text {
            width: parent.width
            text: look.card !== null && look.card.artist !== "" ? "— " + look.card.artist : ""
            color: "#4b5f9e"
            elide: Text.ElideRight
            font.family: "Ink Free"
            font.pixelSize: Math.round(look.w * 0.045)
        }
    }
}
