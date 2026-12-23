import QtQuick
import QtQuick.Shapes

// The outline of a card, filled: what its shadow is cast from and what its
// face is cut to. Most cards are a rounded rectangle; a ticket has a notch
// bitten out above and below its perforation, and a cyberpunk card has two
// corners cut off.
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

    // The capsule's two drops and the neck between them: see LyricCard.
    property vector4d drops: Qt.vector4d(0, 0, 0, 0)
    property real neck: 0

    readonly property bool drawn: outline.look === "ticket" || outline.look === "cyber"
                                  || outline.look === "cybershard"
                                  || outline.look === "capsule"
                                  || outline.look === "newspaper"

    // The small holes a ticket tears along, between its two bites.
    readonly property string holes: {
        if (outline.look !== "ticket" || outline.width <= 0) {
            return "";
        }
        const u = outline.width / 1180;
        const r = 3.1 * u;
        let d = "";
        for (let i = 0; i < 28; ++i) {
            const y = (35 + i * 13.35) * u;
            d += "M" + (outline.tear - r) + " " + y
                 + "a" + r + " " + r + " 0 1 0 " + (2 * r) + " 0a" + r + " " + r + " 0 1 0 " + (-2 * r) + " 0Z";
        }
        return d;
    }

    // A web press cuts its sheets with a toothed knife: the head and the foot
    // of a newspaper are a row of fine, even teeth.
    readonly property var cutByPress: {
        if (outline.look !== "newspaper" || outline.width <= 0) {
            return [];
        }
        const w = outline.width;
        const h = outline.height;
        const count = 138;
        const deep = w * 3 / 690;
        const path = [];
        for (let i = 0; i <= count; ++i) {
            path.push(Qt.point(w * i / count, i % 2 === 0 ? deep : 0));
        }
        for (let i = count; i >= 0; --i) {
            path.push(Qt.point(w * i / count, i % 2 === 0 ? h - deep : h));
        }
        path.push(path[0]);
        return path;
    }

    Rectangle {
        anchors.fill: parent
        visible: !outline.drawn

        color: outline.colour
        radius: outline.radius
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
            fillRule: ShapePath.OddEvenFill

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
            PathSvg { path: outline.holes }
        }
    }

    Shape {
        anchors.fill: parent
        visible: outline.look === "newspaper"
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeWidth: -1
            fillColor: outline.colour

            PathPolyline {
                path: outline.cutByPress
            }
        }
    }

    Shape {
        anchors.fill: parent
        visible: outline.look === "cyber" || outline.look === "cybershard"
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

    // Two drops of liquid run into one: a circle and a pill, joined by a neck
    // that is the outside of a circle touching them both, above and below.
    // card_glass.frag works out the same outline for the glass.
    Shape {
        id: capsule

        anchors.fill: parent
        visible: outline.look === "capsule"
        preferredRendererType: Shape.CurveRenderer

        readonly property real middle: outline.height / 2
        readonly property real r1: outline.drops.y
        readonly property real r2: outline.drops.w
        readonly property real x1: outline.width / 2 + outline.drops.x
        readonly property real x2: outline.width / 2 + outline.drops.z + capsule.r2
        readonly property real between: Math.max(1, capsule.x2 - capsule.x1)
        // The neck's circle, from the round drop's middle.
        readonly property real a: capsule.r1 + outline.neck
        readonly property real b: capsule.r2 + outline.neck
        readonly property real fx: (capsule.between * capsule.between + capsule.a * capsule.a - capsule.b * capsule.b)
                                   / (2 * capsule.between)
        readonly property real fy: Math.sqrt(Math.max(0, capsule.a * capsule.a - capsule.fx * capsule.fx))
        // Where it touches either, up from the middle.
        readonly property point from: Qt.point(capsule.x1 + capsule.r1 * capsule.fx / Math.max(1, capsule.a),
                                               capsule.r1 * capsule.fy / Math.max(1, capsule.a))
        readonly property point to: Qt.point(capsule.x2 + capsule.r2 * (capsule.fx - capsule.between) / Math.max(1, capsule.b),
                                             capsule.r2 * capsule.fy / Math.max(1, capsule.b))

        ShapePath {
            strokeWidth: -1
            fillColor: outline.colour

            startX: capsule.from.x
            startY: capsule.middle - capsule.from.y

            PathArc {
                x: capsule.to.x; y: capsule.middle - capsule.to.y
                radiusX: outline.neck; radiusY: outline.neck
                direction: PathArc.Counterclockwise
            }
            PathArc {
                x: capsule.x2; y: capsule.middle - capsule.r2
                radiusX: capsule.r2; radiusY: capsule.r2
            }
            PathLine { x: outline.width - capsule.r2; y: capsule.middle - capsule.r2 }
            PathArc {
                x: outline.width; y: capsule.middle
                radiusX: capsule.r2; radiusY: capsule.r2
            }
            PathArc {
                x: outline.width - capsule.r2; y: capsule.middle + capsule.r2
                radiusX: capsule.r2; radiusY: capsule.r2
            }
            PathLine { x: capsule.x2; y: capsule.middle + capsule.r2 }
            PathArc {
                x: capsule.to.x; y: capsule.middle + capsule.to.y
                radiusX: capsule.r2; radiusY: capsule.r2
            }
            PathArc {
                x: capsule.from.x; y: capsule.middle + capsule.from.y
                radiusX: outline.neck; radiusY: outline.neck
                direction: PathArc.Counterclockwise
            }
            PathArc {
                x: capsule.from.x; y: capsule.middle - capsule.from.y
                radiusX: capsule.r1; radiusY: capsule.r1
                useLargeArc: true
            }
        }
    }
}
