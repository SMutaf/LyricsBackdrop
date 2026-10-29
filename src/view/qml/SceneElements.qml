import QtQuick
import QtQuick.Shapes

import lw.view

// The scene's own elements: shapes, drawn lines and pictures.
//
// Everything arrives from the model already worked out, including what the
// music has done to it and where the wave along a path has got to. Nothing
// here measures anything or keeps anything: it draws the list it is given,
// at the size of the screen.
//
// Positions and sizes are fractions of the screen, so a scene made on one
// monitor is the same scene on another.
Item {
    id: root

    // The scene from the style model, in the order it is drawn. A model
    // rather than a list: a scene that moves is handed over sixty times a
    // second, and a view given a new list each time throws away everything
    // it has built.
    required property var scene

    // The album art, for whatever draws with it, or an empty URL when there
    // is none.
    required property url artwork

    // A colour taken from that art, fully transparent when there is none,
    // and one taken from the wallpaper the same way.
    required property color accent
    required property color wallpaperColor

    // Where the room the desktop leaves free ends, which is where a taskbar
    // starts. Anything along the bottom is drawn along this.
    required property real floorY

    // Which side of the words this layer is. The list says which side each
    // element belongs on, and the two instances draw one side each.
    required property bool behindTheWords

    // The colour, with however far round the wheel the music has turned it.
    // A colour with nothing to turn, such as white or grey, is left alone.
    function shifted(base, amount) {
        if (amount <= 0.001 || base.hslSaturation <= 0.01) {
            return base;
        }

        const hue = (Math.max(0, base.hslHue) + amount) % 1.0;
        return Qt.hsla(hue, base.hslSaturation, base.hslLightness, base.a);
    }

    Repeater {
        model: root.scene

        delegate: Item {
            id: piece

            // The row's whole element, which is the map the model built.
            required property var element

            readonly property var it: piece.element
            readonly property color tint: root.shifted(piece.it.color, piece.it.hueShift)
            readonly property real glow: piece.it.glow

            anchors.fill: parent
            visible: piece.it.enabled && piece.it.behindTheWords === root.behindTheWords
            opacity: piece.it.opacity

            // --- a drawn line ----------------------------------------------

            Shape {
                anchors.fill: parent
                visible: piece.it.type === "path"

                // The glow is the same line drawn wider and fainter under
                // it, which is what a light source looks like from here.
                ShapePath {
                    strokeColor: Qt.rgba(piece.tint.r, piece.tint.g, piece.tint.b,
                                         0.35 * piece.glow)
                    strokeWidth: Math.max(1, piece.it.thickness * root.height * 4)
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin
                    fillColor: "transparent"

                    PathPolyline {
                        path: piece.it.type === "path" && piece.glow > 0.001
                              ? piece.drawn : []
                    }
                }

                ShapePath {
                    strokeColor: piece.tint
                    strokeWidth: Math.max(1, piece.it.thickness * root.height)
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin

                    fillColor: piece.it.filled
                               ? Qt.rgba(piece.tint.r, piece.tint.g, piece.tint.b, 0.35)
                               : "transparent"

                    PathPolyline {
                        path: piece.it.type === "path" ? piece.drawn : []
                    }
                }
            }

            // The points as the screen has them, closed up if the path is.
            readonly property var drawn: {
                const points = piece.it.drawnPoints;
                if (points === undefined) {
                    return [];
                }

                let made = [];
                for (let index = 0; index < points.length; ++index) {
                    made.push(Qt.point(points[index].x * root.width,
                                       points[index].y * root.height));
                }

                if (piece.it.closed && made.length > 1) {
                    made.push(made[0]);
                }

                return made;
            }

            // --- a circle, a ring or a rectangle ----------------------------

            Rectangle {
                id: body

                visible: piece.it.type === "circle" || piece.it.type === "ring"
                         || piece.it.type === "rectangle"

                width: {
                    if (piece.it.type === "rectangle") {
                        return piece.it.width * root.width;
                    }
                    return piece.it.radius * 2 * root.height;
                }
                height: {
                    if (piece.it.type === "rectangle") {
                        return piece.it.height * root.height;
                    }
                    return piece.it.radius * 2 * root.height;
                }

                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                radius: {
                    if (piece.it.type === "rectangle") {
                        return piece.it.cornerRadius * Math.min(width, height);
                    }
                    return width / 2;
                }

                color: piece.it.type === "ring" ? "transparent" : piece.tint
                border.width: piece.it.type === "ring"
                              ? Math.max(1, piece.it.thickness * root.height) : 0
                border.color: piece.tint
            }

            // The same shape, larger and fainter, which is a glow at the
            // cost of one more rectangle.
            Rectangle {
                visible: body.visible && piece.glow > 0.001
                z: -1

                width: body.width + root.height * 0.03 * piece.glow
                height: body.height + root.height * 0.03 * piece.glow
                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: body.rotation
                transformOrigin: Item.Center
                radius: piece.it.type === "rectangle" ? body.radius : width / 2

                color: Qt.rgba(piece.tint.r, piece.tint.g, piece.tint.b,
                               0.3 * piece.glow)
            }

            // --- strings ----------------------------------------------------

            LyricStrings {
                id: played

                // Every block is built for every element, so each one reads
                // only what its own kind has: a property another kind has
                // not got is undefined, and undefined is a warning a frame.
                readonly property bool here: piece.it.type === "strings"

                visible: played.here

                width: played.here ? piece.it.width * root.width : 0
                height: root.height
                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                strings: played.here ? piece.it.strings : []
                waves: played.here ? piece.it.waves : 10
                gap: played.here ? piece.it.gap : 0
                thicknessPx: played.here ? piece.it.thicknessPx : 1
                glowWidthPx: played.here ? piece.it.glowWidthPx : 0
                glow: piece.glow
                screenHeight: root.height
            }

            // --- a row of bars ----------------------------------------------

            SpectrumBars {
                id: meter

                readonly property bool here: piece.it.type === "spectrum"

                visible: meter.here

                // Across the screen, less whatever margin is asked for, and
                // standing on the floor rather than on the bottom of the
                // screen: a taskbar is not somewhere to draw.
                width: meter.here
                       ? Math.max(0, root.width * (1 - 2 * piece.it.sideMargin)) : 0
                height: meter.here ? piece.it.height * root.height : 0

                x: piece.it.x * root.width - width / 2
                y: Math.min(root.floorY, piece.it.y * root.height) - height

                levels: meter.here ? piece.it.levels : []
                peaks: meter.here ? piece.it.peakAt : []
                peaksShown: meter.here && piece.it.peaks === true

                barStyle: meter.here ? piece.it.barStyle : "soft"
                barWidth: meter.here ? piece.it.barWidth : 0.5
                reflection: meter.here ? piece.it.reflection : 0
                glow: meter.here ? piece.glow : 0

                // White, the colour it was given, or one borrowed from the
                // wallpaper or the album art; a gradient runs from that to
                // the second colour. A borrowed colour that is not there
                // falls back to the one the document holds.
                color: {
                    if (!meter.here) {
                        return "#ffffff";
                    }

                    const mode = piece.it.colorMode;
                    if (mode === "white") {
                        return "#ffffff";
                    }
                    if (mode === "album") {
                        return root.accent.a > 0 ? root.accent : piece.tint;
                    }
                    if (mode === "wallpaper") {
                        return root.wallpaperColor.a > 0 ? root.wallpaperColor : piece.tint;
                    }

                    return piece.tint;
                }

                colorTo: meter.here && piece.it.colorMode === "gradient"
                         ? piece.it.colorTo : meter.color

            }

            // --- a record ---------------------------------------------------

            Item {
                id: turntable

                readonly property bool here: piece.it.type === "record"
                readonly property real side: turntable.here ? piece.it.size * root.height : 0

                visible: turntable.here
                width: turntable.side
                height: turntable.side

                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                // What is under it. Drawn as a circle rather than a blur so
                // that it is one more shape rather than a pass over the
                // whole screen every frame.
                Rectangle {
                    anchors.centerIn: parent

                    width: parent.width * 1.04
                    height: parent.height * 1.04
                    radius: width / 2

                    color: Qt.rgba(0, 0, 0, 0.35)
                    visible: parent.visible
                    z: -1
                }

                VinylRecord {
                    id: disc

                    anchors.fill: parent

                    // The only thing that turns. Everything drawn over it
                    // stays where it is, which is what makes it read as a
                    // record under a light rather than a picture being spun.
                    rotation: turntable.here ? piece.it.angle : 0
                    transformOrigin: Item.Center

                    discColor: piece.tint
                    labelColor: turntable.here ? piece.it.labelColor : "transparent"

                    // The album art goes on the label, which the record
                    // paints: a picture cut to a circle needs a shader,
                    // and this has to be drawn on machines that have none.
                    artwork: turntable.here ? root.artwork : ""
                }

                // The light across it, which does not turn. Two soft bands
                // rather than a highlight: a record picks up whatever is
                // above it in two long reflections.
                Shape {
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer
                    opacity: 0.5

                    ShapePath {
                        strokeWidth: -1
                        fillGradient: LinearGradient {
                            x1: 0
                            y1: 0
                            x2: turntable.width
                            y2: turntable.height

                            GradientStop { position: 0.0; color: "#00ffffff" }
                            GradientStop { position: 0.30; color: "#2effffff" }
                            GradientStop { position: 0.44; color: "#06ffffff" }
                            GradientStop { position: 0.62; color: "#1cffffff" }
                            GradientStop { position: 0.80; color: "#04ffffff" }
                            GradientStop { position: 1.0; color: "#00ffffff" }
                        }

                        PathAngleArc {
                            centerX: turntable.width / 2
                            centerY: turntable.height / 2
                            radiusX: turntable.width / 2
                            radiusY: turntable.height / 2
                            startAngle: 0
                            sweepAngle: 360
                        }
                    }
                }

                // The needle, which rests further in the longer the record
                // has been playing. Off unless somebody asks for it.
                Item {
                    visible: turntable.here && piece.it.showTonearm === true

                    width: parent.width
                    height: parent.height

                    Rectangle {
                        id: pivot

                        x: parent.width * 0.96
                        y: parent.height * 0.08
                        width: parent.width * 0.07
                        height: width
                        radius: width / 2

                        color: Qt.rgba(1, 1, 1, 0.22)
                    }

                    Rectangle {
                        width: parent.width * 0.52
                        height: Math.max(2, parent.width * 0.012)
                        radius: height / 2

                        x: pivot.x + pivot.width / 2 - width
                        y: pivot.y + pivot.height / 2 - height / 2

                        // Swung in while it is playing and lifted off again
                        // when it stops, which is the one thing the needle
                        // has to do.
                        rotation: turntable.here ? 28 - 10 * piece.it.spin : 28
                        transformOrigin: Item.Right

                        color: Qt.rgba(1, 1, 1, 0.3)
                    }
                }
            }

            // --- a picture --------------------------------------------------

            Image {
                visible: piece.it.type === "image" && source.toString() !== ""

                width: piece.it.width * root.width
                height: piece.it.height * root.height
                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                source: piece.it.type === "image" && piece.it.source !== ""
                        ? "file:///" + piece.it.source : ""
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                smooth: true
            }
        }
    }
}
