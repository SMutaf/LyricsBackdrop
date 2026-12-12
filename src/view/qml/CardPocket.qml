import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs

// A click-wheel music player of the late 2000s, drawn to its published
// measurements: 61.8 by 103.5 mm, a 2.5-inch screen of four by three (50.8 by
// 38.1 mm) near the top of the face, and under it the wheel, 38 mm across,
// with its centre button. The face is bead-blasted aluminium, silver with a
// white wheel or, for a dark cover, black with a black one; the wheel's four
// labels are printed light on it. No maker's name or mark is on it.
//
// The screen is the player's "Now Playing" page: a pale grey bar with the
// play mark, its title and the battery; the cover at the left with its
// reflection under it and the song, the singer and where in the words it is
// beside it; the words; and along the foot the progress bar, filled as far
// as the song has gone.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real mm: look.w / 61.8
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.3

    // Silver, or black when the cover is dark.
    readonly property bool black: look.base.hslLightness < 0.28
    readonly property color face: look.black ? "#2a2b2e" : "#d3d5d8"
    readonly property color wheelTop: look.black ? "#2b2c2f" : "#fbfbfb"
    readonly property color wheelFoot: look.black ? "#151517" : "#e9e9ea"
    readonly property color label: look.black ? "#9a9ba0" : "#b8b9bd"

    // The screen, in the face's millimetres.
    readonly property rect screenRect: Qt.rect(5.5 * look.mm, 7.6 * look.mm, 50.8 * look.mm, 38.1 * look.mm)
    readonly property real px: look.screenRect.width / 320

    // --- the face ------------------------------------------------------------

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.lighter(look.face, 1.06) }
            GradientStop { position: 1.0; color: Qt.darker(look.face, 1.06) }
        }
    }

    // The blasted aluminium takes the light softly along its rounded edge.
    Rectangle {
        anchors.fill: parent
        anchors.margins: 0.6 * look.mm
        radius: Math.round(look.w * 0.1)
        color: "transparent"
        border.width: Math.max(1, 0.5 * look.mm)
        border.color: Qt.rgba(1, 1, 1, look.black ? 0.06 : 0.35)
    }

    // The glass over the screen: black round the panel itself.
    Rectangle {
        x: look.screenRect.x - 1.4 * look.mm
        y: look.screenRect.y - 1.4 * look.mm
        width: look.screenRect.width + 2.8 * look.mm
        height: look.screenRect.height + 2.8 * look.mm
        radius: 1.2 * look.mm
        color: "#050505"
    }

    // --- the screen ----------------------------------------------------------

    Item {
        id: screen

        x: look.screenRect.x
        y: look.screenRect.y
        width: look.screenRect.width
        height: look.screenRect.height
        clip: true

        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#ffffff" }
                GradientStop { position: 1.0; color: "#eceef0" }
            }
        }

        // The title bar: 20 of the screen's 240 rows.
        Rectangle {
            id: bar

            width: parent.width
            height: 20 * look.px
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#fefefe" }
                GradientStop { position: 0.55; color: "#e4e5e7" }
                GradientStop { position: 1.0; color: "#c9cbce" }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: Math.max(1, look.px)
                color: "#7d8085"
            }

            // The play mark, or the pause.
            Shape {
                x: 7 * look.px
                y: 5 * look.px
                width: 9 * look.px
                height: 10 * look.px
                visible: look.playing
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeWidth: -1
                    fillGradient: LinearGradient {
                        y1: 0
                        y2: 10 * look.px
                        GradientStop { position: 0.0; color: "#5fa3e8" }
                        GradientStop { position: 1.0; color: "#1c5fae" }
                    }
                    startX: 0
                    startY: 0
                    PathLine { x: 9 * look.px; y: 5 * look.px }
                    PathLine { x: 0; y: 10 * look.px }
                    PathLine { x: 0; y: 0 }
                }
            }

            Row {
                x: 7 * look.px
                y: 5 * look.px
                spacing: 2 * look.px
                visible: !look.playing

                Repeater {
                    model: 2

                    Rectangle {
                        width: 3 * look.px
                        height: 10 * look.px
                        color: "#2b5d99"
                    }
                }
            }

            Text {
                anchors.centerIn: parent
                text: "Now Playing"
                color: "#111111"
                font.family: "Arial"
                font.bold: true
                font.pixelSize: Math.round(12 * look.px)
            }

            // The battery: a glossy green fill.
            Rectangle {
                id: battery

                x: parent.width - 30 * look.px
                y: 5 * look.px
                width: 21 * look.px
                height: 10 * look.px
                radius: 1.5 * look.px
                color: "#ffffff"
                border.width: Math.max(1, look.px)
                border.color: "#4f5257"

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: 2 * look.px
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#b9f08e" }
                        GradientStop { position: 0.5; color: "#5fc23a" }
                        GradientStop { position: 1.0; color: "#3b9a22" }
                    }
                }

                Rectangle {
                    x: parent.width
                    anchors.verticalCenter: parent.verticalCenter
                    width: 2 * look.px
                    height: 4 * look.px
                    color: "#4f5257"
                }
            }
        }

        // The cover and its reflection.
        CardCover {
            id: art

            x: 12 * look.px
            y: 30 * look.px
            width: 88 * look.px
            height: width

            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }

        Item {
            x: art.x
            y: art.y + art.height + look.px
            width: art.width
            height: 12 * look.px
            clip: true

            CardCover {
                width: art.width
                height: art.height
                art: art.art
                colour: art.colour
                opacity: 0.3
                transform: Scale { origin.y: art.height / 2; yScale: -1 }
                y: 0
            }

            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.2) }
                    GradientStop { position: 1.0; color: "#eff0f2" }
                }
            }
        }

        Column {
            x: art.x + art.width + 12 * look.px
            width: screen.width - x - 10 * look.px
            y: art.y + 8 * look.px
            spacing: 3 * look.px

            Text {
                width: parent.width
                text: look.card !== null ? look.card.title : ""
                elide: Text.ElideRight
                color: "#000000"
                font.family: "Arial"
                font.bold: true
                font.pixelSize: Math.round(15 * look.px)
            }

            Text {
                width: parent.width
                text: look.card !== null ? look.card.artist : ""
                elide: Text.ElideRight
                color: "#333333"
                font.family: "Arial"
                font.bold: true
                font.pixelSize: Math.round(13 * look.px)
            }

            Text {
                text: look.card !== null && look.card.lineCount > 0
                      ? look.card.lineNumber + " of " + look.card.lineCount : ""
                color: "#7a7a7a"
                font.family: "Arial"
                font.pixelSize: Math.round(12 * look.px)
            }
        }

        // The words go between the cover's reflection and the bar.

        // The progress bar, glossy.
        Rectangle {
            id: track

            x: 12 * look.px
            y: 206 * look.px
            width: screen.width - 24 * look.px
            height: 9 * look.px
            color: "#ffffff"
            border.width: Math.max(1, look.px)
            border.color: "#6f7378"

            Rectangle {
                x: look.px
                y: look.px
                width: Math.max(0, (track.width - 2 * look.px) * look.progress)
                height: track.height - 2 * look.px
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#a9d2fa" }
                    GradientStop { position: 0.45; color: "#4f97e3" }
                    GradientStop { position: 0.55; color: "#2c78cf" }
                    GradientStop { position: 1.0; color: "#3b8be0" }
                }
            }
        }

    }

    // --- the wheel -----------------------------------------------------------

    Item {
        id: wheel

        readonly property real side: 38 * look.mm

        x: (look.w - wheel.side) / 2
        y: 71.6 * look.mm - wheel.side / 2
        width: wheel.side
        height: wheel.side

        // A faint ring where the wheel meets the face.
        Rectangle {
            anchors.centerIn: parent
            width: parent.width + 0.6 * look.mm
            height: width
            radius: width / 2
            color: Qt.rgba(0, 0, 0, look.black ? 0.35 : 0.12)
        }

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: look.wheelTop }
                GradientStop { position: 1.0; color: look.wheelFoot }
            }
        }

        component Mark: Text {
            color: look.label
            font.family: "Arial"
            font.bold: true
            font.pixelSize: Math.round(3.2 * look.mm)
        }

        Mark {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 3.2 * look.mm
            text: "MENU"
            font.letterSpacing: 0.25 * look.mm
        }

        // The other three are marks rather than words: drawn, as printed.
        component Triangle: Shape {
            id: tri

            property bool pointsBack: false
            width: 2.2 * look.mm
            height: 2.6 * look.mm
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: -1
                fillColor: look.label
                startX: tri.pointsBack ? tri.width : 0
                startY: 0
                PathLine { x: tri.pointsBack ? 0 : tri.width; y: tri.height / 2 }
                PathLine { x: tri.pointsBack ? tri.width : 0; y: tri.height }
            }
        }

        component Bar: Rectangle {
            width: 0.55 * look.mm
            height: 2.6 * look.mm
            color: look.label
        }

        // Back: a bar and two triangles pointing left.
        Row {
            x: 3.4 * look.mm
            anchors.verticalCenter: parent.verticalCenter
            Bar {}
            Triangle { pointsBack: true }
            Triangle { pointsBack: true }
        }

        // On: two triangles pointing right and a bar.
        Row {
            x: wheel.side - 3.4 * look.mm - width
            anchors.verticalCenter: parent.verticalCenter
            Triangle {}
            Triangle {}
            Bar {}
        }

        // Play and pause.
        Row {
            anchors.horizontalCenter: parent.horizontalCenter
            y: wheel.side - 3.4 * look.mm - height
            spacing: 0.5 * look.mm
            Triangle {}
            Bar {}
            Bar {}
        }

        // The centre button: the face's own metal, a touch domed.
        Rectangle {
            anchors.centerIn: parent
            width: 14.6 * look.mm
            height: width
            radius: width / 2
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.darker(look.face, 1.08) }
                GradientStop { position: 1.0; color: Qt.lighter(look.face, 1.06) }
            }
            border.width: Math.max(1, 0.2 * look.mm)
            border.color: Qt.rgba(0, 0, 0, look.black ? 0.4 : 0.14)
        }
    }
}
