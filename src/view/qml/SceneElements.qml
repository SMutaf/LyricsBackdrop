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

    // The list from the style model, in the order it is drawn.
    required property var elements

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
        model: root.elements

        delegate: Item {
            id: element

            required property var modelData

            readonly property var it: element.modelData
            readonly property color tint: root.shifted(element.it.color, element.it.hueShift)
            readonly property real glow: element.it.glow

            anchors.fill: parent
            visible: element.it.enabled && element.it.behindTheWords === root.behindTheWords
            opacity: element.it.opacity

            // --- a drawn line ----------------------------------------------

            Shape {
                anchors.fill: parent
                visible: element.it.type === "path"

                // The glow is the same line drawn wider and fainter under
                // it, which is what a light source looks like from here.
                ShapePath {
                    strokeColor: Qt.rgba(element.tint.r, element.tint.g, element.tint.b,
                                         0.35 * element.glow)
                    strokeWidth: Math.max(1, element.it.thickness * root.height * 4)
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin
                    fillColor: "transparent"

                    PathPolyline {
                        path: element.it.type === "path" && element.glow > 0.001
                              ? element.drawn : []
                    }
                }

                ShapePath {
                    strokeColor: element.tint
                    strokeWidth: Math.max(1, element.it.thickness * root.height)
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin

                    fillColor: element.it.filled
                               ? Qt.rgba(element.tint.r, element.tint.g, element.tint.b, 0.35)
                               : "transparent"

                    PathPolyline {
                        path: element.it.type === "path" ? element.drawn : []
                    }
                }
            }

            // The points as the screen has them, closed up if the path is.
            readonly property var drawn: {
                const points = element.it.drawnPoints;
                if (points === undefined) {
                    return [];
                }

                let made = [];
                for (let index = 0; index < points.length; ++index) {
                    made.push(Qt.point(points[index].x * root.width,
                                       points[index].y * root.height));
                }

                if (element.it.closed && made.length > 1) {
                    made.push(made[0]);
                }

                return made;
            }

            // --- a circle, a ring or a rectangle ----------------------------

            Rectangle {
                id: body

                visible: element.it.type === "circle" || element.it.type === "ring"
                         || element.it.type === "rectangle"

                width: {
                    if (element.it.type === "rectangle") {
                        return element.it.width * root.width;
                    }
                    return element.it.radius * 2 * root.height;
                }
                height: {
                    if (element.it.type === "rectangle") {
                        return element.it.height * root.height;
                    }
                    return element.it.radius * 2 * root.height;
                }

                x: element.it.x * root.width - width / 2
                y: element.it.y * root.height - height / 2

                rotation: element.it.rotation
                transformOrigin: Item.Center

                radius: {
                    if (element.it.type === "rectangle") {
                        return element.it.cornerRadius * Math.min(width, height);
                    }
                    return width / 2;
                }

                color: element.it.type === "ring" ? "transparent" : element.tint
                border.width: element.it.type === "ring"
                              ? Math.max(1, element.it.thickness * root.height) : 0
                border.color: element.tint
            }

            // The same shape, larger and fainter, which is a glow at the
            // cost of one more rectangle.
            Rectangle {
                visible: body.visible && element.glow > 0.001
                z: -1

                width: body.width + root.height * 0.03 * element.glow
                height: body.height + root.height * 0.03 * element.glow
                x: element.it.x * root.width - width / 2
                y: element.it.y * root.height - height / 2

                rotation: body.rotation
                transformOrigin: Item.Center
                radius: element.it.type === "rectangle" ? body.radius : width / 2

                color: Qt.rgba(element.tint.r, element.tint.g, element.tint.b,
                               0.3 * element.glow)
            }

            // --- strings ----------------------------------------------------

            LyricStrings {
                visible: element.it.type === "strings"

                width: element.it.width * root.width
                height: root.height
                x: element.it.x * root.width - width / 2
                y: element.it.y * root.height - height / 2

                rotation: element.it.rotation
                transformOrigin: Item.Center

                strings: element.it.type === "strings" ? element.it.strings : []
                gap: element.it.gap
                thicknessPx: element.it.thicknessPx
                glowWidthPx: element.it.glowWidthPx
                glow: element.glow
                screenHeight: root.height
            }

            // --- a picture --------------------------------------------------

            Image {
                visible: element.it.type === "image" && source.toString() !== ""

                width: element.it.width * root.width
                height: element.it.height * root.height
                x: element.it.x * root.width - width / 2
                y: element.it.y * root.height - height / 2

                rotation: element.it.rotation
                transformOrigin: Item.Center

                source: element.it.type === "image" && element.it.source !== ""
                        ? "file:///" + element.it.source : ""
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                smooth: true
            }
        }
    }
}
