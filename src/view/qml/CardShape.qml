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
                                  || outline.look === "cybershard"
                                  || outline.look === "receipt"

    // A till roll's torn ends. Torn against the printer's serrated bar, a
    // roll leaves fine, shallow teeth -- forty or so across eighty
    // millimetres -- that are never quite even: each a little wider or
    // narrower, deeper or shallower, with a fibre left standing here and
    // there, and the whole tear running a little askew. Drawn from a fixed
    // seed, so the same card always tears the same way.
    readonly property var teeth: {
        if (outline.look !== "receipt" || outline.width <= 0) {
            return [];
        }
        let seed = 20261212;
        const random = () => {
            seed = (seed * 1103515245 + 12345) % 2147483648;
            return seed / 2147483648;
        };
        const w = outline.width;
        const h = outline.height;
        const count = 38;
        const step = w / count;
        const deep = w * 0.011;

        // One edge, as offsets into the paper from the line it is torn along.
        const edge = (skew) => {
            const points = [];
            for (let i = 0; i <= count; ++i) {
                const x = i === 0 || i === count ? i * step
                                                 : (i + (random() - 0.5) * 0.35) * step;
                const lean = skew * (x / w - 0.5) + 0.0035 * w * Math.sin(x / w * 5.3 + skew * 40);
                points.push(Qt.point(x, lean));
                if (i < count) {
                    // The tooth's point, off its middle, and now and then a
                    // fibre beside it.
                    const tip = (i + 0.5 + (random() - 0.5) * 0.3) * step;
                    const depth = deep * (0.55 + random() * 0.9);
                    points.push(Qt.point(tip, lean + depth));
                    if (random() < 0.18) {
                        points.push(Qt.point(tip + step * 0.12, lean + depth * 0.45));
                        points.push(Qt.point(tip + step * 0.2, lean + depth * 0.8));
                    }
                }
            }
            return points;
        };

        const top = edge(w * 0.006);
        const foot = edge(-w * 0.008);
        const lift = deep * 1.2;
        const points = [];
        for (let i = 0; i < top.length; ++i) {
            points.push(Qt.point(top[i].x, lift - top[i].y + deep));
        }
        for (let i = foot.length - 1; i >= 0; --i) {
            points.push(Qt.point(foot[i].x, h - lift + foot[i].y - deep));
        }
        points.push(points[0]);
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
