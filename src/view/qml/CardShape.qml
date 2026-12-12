import QtQuick
import QtQuick.Shapes

// The outline of a card, filled: what its shadow is cast from and what its
// face is cut to. Most cards are a rounded rectangle; a ticket has a notch
// bitten out above and below its perforation, a cyberpunk card has two
// corners cut off, and a sticky note curls at one corner.
Item {
    id: outline

    property string look: ""
    property real radius: 0
    property color colour: "white"

    // Where a ticket tears, and how big the bites are.
    property real tear: 0
    property real notch: 0

    // How much of a corner is cut away.
    property real cut: 0

    readonly property bool drawn: outline.look === "ticket" || outline.look === "cyber"
                                  || outline.look === "receipt"

    // A till roll's torn ends: teeth along the top and the foot.
    readonly property var teeth: {
        if (outline.look !== "receipt" || outline.width <= 0) {
            return [];
        }
        const count = Math.max(6, Math.round(outline.width / (outline.width * 0.05)));
        const step = outline.width / count;
        const deep = outline.width * 0.022;
        const points = [];
        for (let i = 0; i <= count; ++i) {
            points.push(Qt.point(i * step, i % 2 === 0 ? 0 : deep));
        }
        for (let i = count; i >= 0; --i) {
            points.push(Qt.point(i * step, outline.height - (i % 2 === 0 ? 0 : deep)));
        }
        points.push(Qt.point(0, 0));
        return points;
    }

    Rectangle {
        anchors.fill: parent
        visible: !outline.drawn

        color: outline.colour
        radius: outline.look === "note" ? 0 : outline.radius
        topLeftRadius: outline.look === "note" ? 2 : outline.radius
        topRightRadius: outline.look === "note" ? 2 : outline.radius
        bottomLeftRadius: outline.look === "note" ? 2 : outline.radius
        bottomRightRadius: outline.look === "note" ? Math.round(outline.width * 0.12) : outline.radius
        antialiasing: true
    }

    Shape {
        anchors.fill: parent
        visible: outline.look === "ticket"
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            readonly property real r: Math.min(outline.radius, outline.height / 4)
            readonly property real w: outline.width
            readonly property real h: outline.height
            readonly property real n: outline.notch

            strokeWidth: -1
            fillColor: outline.colour

            startX: r
            startY: 0

            PathLine { x: outline.tear - outline.notch; y: 0 }
            PathArc {
                x: outline.tear + outline.notch; y: 0
                radiusX: outline.notch; radiusY: outline.notch
                direction: PathArc.Counterclockwise
            }
            PathLine { x: outline.width - Math.min(outline.radius, outline.height / 4); y: 0 }
            PathArc {
                x: outline.width; y: Math.min(outline.radius, outline.height / 4)
                radiusX: Math.min(outline.radius, outline.height / 4)
                radiusY: Math.min(outline.radius, outline.height / 4)
            }
            PathLine { x: outline.width; y: outline.height - Math.min(outline.radius, outline.height / 4) }
            PathArc {
                x: outline.width - Math.min(outline.radius, outline.height / 4); y: outline.height
                radiusX: Math.min(outline.radius, outline.height / 4)
                radiusY: Math.min(outline.radius, outline.height / 4)
            }
            PathLine { x: outline.tear + outline.notch; y: outline.height }
            PathArc {
                x: outline.tear - outline.notch; y: outline.height
                radiusX: outline.notch; radiusY: outline.notch
                direction: PathArc.Counterclockwise
            }
            PathLine { x: Math.min(outline.radius, outline.height / 4); y: outline.height }
            PathArc {
                x: 0; y: outline.height - Math.min(outline.radius, outline.height / 4)
                radiusX: Math.min(outline.radius, outline.height / 4)
                radiusY: Math.min(outline.radius, outline.height / 4)
            }
            PathLine { x: 0; y: Math.min(outline.radius, outline.height / 4) }
            PathArc {
                x: Math.min(outline.radius, outline.height / 4); y: 0
                radiusX: Math.min(outline.radius, outline.height / 4)
                radiusY: Math.min(outline.radius, outline.height / 4)
            }
        }
    }

    Shape {
        anchors.fill: parent
        visible: outline.look === "cyber"
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillColor: outline.colour

            startX: 0
            startY: 0

            PathLine { x: outline.width - outline.cut; y: 0 }
            PathLine { x: outline.width; y: outline.cut }
            PathLine { x: outline.width; y: outline.height }
            PathLine { x: outline.cut; y: outline.height }
            PathLine { x: 0; y: outline.height - outline.cut }
            PathLine { x: 0; y: 0 }
        }
    }

    Shape {
        anchors.fill: parent
        visible: outline.look === "receipt"
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillColor: outline.colour

            PathPolyline {
                path: outline.teeth
            }
        }
    }
}
