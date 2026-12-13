import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

import "card_specs.js" as Specs

// A compact cassette. The shell is a scan of a real blank one -- "Unlabelled
// audio cassette" by Ubcule on Wikimedia Commons, given to the public domain
// under CC0 -- so its ribs, screws, hubs and tape counter are the moulded
// plastic itself rather than a drawing of it. Every place named below is a
// fraction of that scan, measured on it.
//
// Over it goes a paper label of our own, cut round the window the way real
// labels were: the song and its singer written on the top line in pen, the
// words on the lines under it, and a band in the cover's colour along the
// foot with the side and the tape's type on it. The shell takes a little of
// the cover's colour too, as tapes came in colours. While the song plays the
// hubs turn, and a red mark on the moulded counter moves from 100 to 0 as
// the song goes.
Item {
    id: look

    property Item card
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.3
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"
    readonly property real tint: look.card !== null ? look.card.tint : 0.85
    readonly property string title: look.card !== null ? look.card.title : ""
    readonly property string artist: look.card !== null ? look.card.artist : ""

    readonly property color ink: "#1d2a5a"
    readonly property color paper: "#f4eddd"
    // As made, the shell is white and the band navy; the album's colour or
    // one chosen tints both.
    readonly property bool plain: look.card === null || look.card.colourMode === "own"
    readonly property color band: look.plain ? "#26336e" : Qt.hsla(look.base.hslHue, Math.min(0.7, Math.max(0.3, look.base.hslSaturation)),
                                          Math.min(0.42, Math.max(0.28, look.base.hslLightness)), 1)

    // The scan, in its own pixels: 1180 by 754.
    readonly property real scanWidth: 1180
    readonly property real scanHeight: 754
    readonly property real sx: look.width / look.scanWidth
    readonly property real sy: look.height / look.scanHeight

    // The hubs: centres and the radius of the grey disc round each.
    readonly property var hubs: [Qt.point(346, 340), Qt.point(844, 340)]
    readonly property real hubRadius: 68

    // The label, and the hole cut in it round the window and the hubs.
    readonly property rect label: Qt.rect(look.width * 0.052, look.height * 0.085,
                                          look.width * 0.893, look.height * 0.63)
    readonly property rect hole: Qt.rect(look.width * 0.205, look.height * 0.322,
                                         look.width * 0.59, look.height * 0.258)

    // The shell and its turning hubs, drawn together so that the cover's
    // colour goes into all of it at once.
    Item {
        id: body

        anchors.fill: parent
        visible: false

        Image {
            id: scan

            anchors.fill: parent
            source: "images/cassette_shell.jpg"
            smooth: true
            mipmap: true
        }

        Repeater {
            model: look.hubs

            Item {
                id: hub

                required property point modelData

                x: (hub.modelData.x - look.hubRadius) * look.sx
                y: (hub.modelData.y - look.hubRadius) * look.sy
                width: look.hubRadius * 2 * look.sx
                height: look.hubRadius * 2 * look.sy

                Image {
                    id: piece

                    anchors.fill: parent
                    source: scan.source
                    sourceClipRect: Qt.rect(hub.modelData.x - look.hubRadius, hub.modelData.y - look.hubRadius,
                                            look.hubRadius * 2, look.hubRadius * 2)
                    smooth: true
                    visible: false
                }

                Rectangle {
                    id: round

                    anchors.fill: parent
                    radius: width / 2
                    visible: false
                    layer.enabled: true
                }

                MultiEffect {
                    id: turning

                    anchors.fill: parent
                    source: piece
                    maskEnabled: true
                    maskSource: round

                    RotationAnimation on rotation {
                        running: look.playing
                        loops: Animation.Infinite
                        from: 0
                        to: -360
                        duration: 4200
                    }
                }
            }
        }
    }

    MultiEffect {
        anchors.fill: parent
        source: body
        colorization: look.plain ? 0 : 0.32 * look.tint
        colorizationColor: look.base
    }

    // The label: paper, with the window cut out of it.
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            fillRule: ShapePath.OddEvenFill
            fillColor: look.paper
            strokeColor: Qt.rgba(0, 0, 0, 0.14)
            strokeWidth: 1

            PathRectangle {
                x: look.label.x
                y: look.label.y
                width: look.label.width
                height: look.label.height
                radius: look.width * 0.008
            }
            PathRectangle {
                x: look.hole.x
                y: look.hole.y
                width: look.hole.width
                height: look.hole.height
                radius: look.hole.height / 2
            }
        }
    }

    // The band along the label's foot.
    Rectangle {
        x: look.label.x
        y: look.height * 0.6
        width: look.label.width
        height: look.label.y + look.label.height - y
        bottomLeftRadius: look.width * 0.008
        bottomRightRadius: look.width * 0.008
        color: look.band

        Text {
            anchors.left: parent.left
            anchors.leftMargin: look.width * 0.03
            anchors.verticalCenter: parent.verticalCenter
            text: "TYPE I · NORMAL POSITION"
            color: Qt.rgba(1, 1, 1, 0.85)
            font.family: "Bahnschrift"
            font.pixelSize: Math.max(6, Math.round(look.height * 0.032))
            font.letterSpacing: look.width * 0.004
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: look.width * 0.03
            anchors.verticalCenter: parent.verticalCenter
            text: "STEREO"
            color: Qt.rgba(1, 1, 1, 0.85)
            font.family: "Bahnschrift"
            font.pixelSize: Math.max(6, Math.round(look.height * 0.032))
            font.letterSpacing: look.width * 0.004
        }
    }

    // The side, left of the window, and the tape's length, right of it.
    Text {
        x: look.label.x
        width: look.hole.x - look.label.x
        y: look.hole.y
        height: look.hole.height
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: "A"
        color: look.band
        font.family: "Bahnschrift"
        font.weight: Font.Bold
        font.pixelSize: Math.round(look.height * 0.14)
    }

    Rectangle {
        readonly property real room: look.label.x + look.label.width - (look.hole.x + look.hole.width)

        x: look.hole.x + look.hole.width + (room - width) / 2
        anchors.verticalCenter: undefined
        y: look.hole.y + (look.hole.height - height) / 2
        width: look.width * 0.075
        height: look.height * 0.085
        color: "transparent"
        border.color: look.band
        border.width: Math.max(1, look.width * 0.003)
        radius: look.width * 0.006

        Text {
            anchors.centerIn: parent
            text: "60"
            color: look.band
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
            font.pixelSize: Math.round(look.height * 0.052)
        }
    }

    // The lines written on: the song on the first, the words on the others.
    Repeater {
        model: [0.168, 0.243, 0.313]

        Rectangle {
            required property real modelData

            x: look.width * 0.08
            width: look.width * 0.84
            y: look.height * modelData
            height: Math.max(1, look.height * 0.0025)
            color: Qt.rgba(0.35, 0.45, 0.7, 0.35)
        }
    }

    Text {
        x: look.width * 0.09
        width: look.width * 0.82
        y: look.height * 0.168 - height + look.height * 0.012
        text: look.artist === "" ? look.title : look.title + "  —  " + look.artist
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignHCenter
        color: look.ink
        font.family: "Ink Free"
        font.weight: Font.Bold
        font.pixelSize: Math.round(look.height * 0.06)
    }

    // The mark on the counter: from 100 at the start of the song to 0 at its
    // end, over the counter moulded under the window.
    Rectangle {
        x: look.width * (0.396 + (0.600 - 0.396) * look.progress) - width / 2
        y: look.height * 0.462
        width: Math.max(1.5, look.width * 0.0035)
        height: look.height * 0.04
        radius: width / 2
        color: "#d0342c"
    }
}
