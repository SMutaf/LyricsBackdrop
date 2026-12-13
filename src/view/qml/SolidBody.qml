import QtQuick

// The body of a card that is a thing with depth -- a tape, a pocket player --
// seen turned a little in space: its sides, drawn in true perspective behind
// the face, which is turned with the same matrix by whoever shows it.
//
// The face's outline, a rounded rectangle, is walked round in short steps;
// each step and the same step pushed back by the depth make one facet of the
// side. Every facet is turned and projected as a point of the real object
// would be, and only those turned towards the eye are drawn, each lit by how
// squarely it faces the light: a key light from above and to the left of
// the viewer, a little light from all round, and for polished metal the
// bright and dark bands of the room reflected in it. Along the face's edge
// a fine line catches the light where the edge turns towards it, and a
// moulded shell gets the seam where its two halves meet.
Canvas {
    id: body

    // Its edges drawn smooth, and at the screen's own pixels.
    antialiasing: true
    renderStrategy: Canvas.Cooperative
    // The face, in this item's own coordinates.
    property real faceX: 0
    property real faceY: 0
    property real faceWidth: 0
    property real faceHeight: 0
    property real corner: 0
    property real depth: 0

    // How the thing is turned, in degrees: about the upright axis (the
    // right side comes into view) and about the level one (the top does).
    property real turnY: 0
    property real turnX: 0
    // How far the eye is from the face, in pixels.
    property real distance: 1600

    // "plastic" or "chrome".
    property string material: "plastic"
    property color colour: "#9a9ca3"
    property bool seam: false

    // The light, towards which a facet must face to be lit.
    readonly property vector3d light: Qt.vector3d(-0.45, -0.62, 0.64).normalized()

    onTurnYChanged: requestPaint()
    onTurnXChanged: requestPaint()
    onDepthChanged: requestPaint()
    onColourChanged: requestPaint()
    onFaceWidthChanged: requestPaint()
    onFaceHeightChanged: requestPaint()
    onFaceXChanged: requestPaint()
    onFaceYChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    function rotated(v) {
        const ay = body.turnY * Math.PI / 180;
        const ax = body.turnX * Math.PI / 180;
        // About the upright axis, then the level one.
        const x1 = v.x * Math.cos(ay) + v.z * Math.sin(ay);
        const z1 = -v.x * Math.sin(ay) + v.z * Math.cos(ay);
        const y2 = v.y * Math.cos(ax) - z1 * Math.sin(ax);
        const z2 = v.y * Math.sin(ax) + z1 * Math.cos(ax);
        return Qt.vector3d(x1, y2, z2);
    }

    // A point of the thing, from the face's middle, to where it is seen.
    function seen(x, y, z) {
        const cx = body.faceX + body.faceWidth / 2;
        const cy = body.faceY + body.faceHeight / 2;
        const q = body.rotated(Qt.vector3d(x - cx, y - cy, z));
        const w = 1 - q.z / body.distance;
        return Qt.point(cx + q.x / w, cy + q.y / w);
    }

    // The face's outline, round the corners in small steps, with each
    // point's outward direction.
    function outline() {
        const x0 = body.faceX;
        const y0 = body.faceY;
        const w = body.faceWidth;
        const h = body.faceHeight;
        const r = Math.min(body.corner, w / 2, h / 2);
        const steps = 10;
        const corners = [
            { cx: x0 + w - r, cy: y0 + r, from: -Math.PI / 2 },
            { cx: x0 + w - r, cy: y0 + h - r, from: 0 },
            { cx: x0 + r, cy: y0 + h - r, from: Math.PI / 2 },
            { cx: x0 + r, cy: y0 + r, from: Math.PI }
        ];
        const points = [];
        for (const c of corners) {
            for (let i = 0; i <= steps; ++i) {
                const a = c.from + (Math.PI / 2) * i / steps;
                points.push({ x: c.cx + r * Math.cos(a), y: c.cy + r * Math.sin(a),
                              nx: Math.cos(a), ny: Math.sin(a) });
            }
        }
        return points;
    }

    function shade(normal) {
        const n = body.rotated(normal);
        const facing = Math.max(0, n.x * body.light.x + n.y * body.light.y + n.z * body.light.z);
        if (body.material === "chrome") {
            // Polished steel shows the room more than its own colour: a
            // bright band of the sky where it faces up and toward the eye,
            // dark where it turns to the floor, and a hot line where it
            // throws the key light straight back.
            const up = -n.y;
            const sky = 0.5 + 0.5 * Math.tanh(up * 3.0 + n.x * -1.2);
            const glint = Math.pow(facing, 18);
            const v = 0.18 + 0.7 * sky + 0.5 * glint;
            return Qt.rgba(Math.min(1, v * 0.97), Math.min(1, v * 0.99), Math.min(1, v * 1.02), 1);
        }
        const lit = 0.38 + 0.62 * facing;
        const glint = Math.pow(facing, 30) * 0.35;
        return Qt.rgba(Math.min(1, body.colour.r * lit + glint),
                       Math.min(1, body.colour.g * lit + glint),
                       Math.min(1, body.colour.b * lit + glint), 1);
    }

    onPaint: {
        const ctx = getContext("2d");
        ctx.reset();
        if (body.faceWidth <= 0 || body.depth <= 0) {
            return;
        }

        const ring = body.outline();
        const back = -body.depth;

        // The sides.
        for (let i = 0; i < ring.length; ++i) {
            const a = ring[i];
            const b = ring[(i + 1) % ring.length];
            const nx = (a.nx + b.nx) / 2;
            const ny = (a.ny + b.ny) / 2;
            const n = body.rotated(Qt.vector3d(nx, ny, 0));
            if (n.z <= 0.0001) {
                continue;
            }
            const p1 = body.seen(a.x, a.y, 0);
            const p2 = body.seen(b.x, b.y, 0);
            const p3 = body.seen(b.x, b.y, back);
            const p4 = body.seen(a.x, a.y, back);

            // Lit across its depth too: the edge nearest the face a little
            // brighter, where the rounding of the mould catches the light.
            const near = body.shade(Qt.vector3d(nx * 0.8, ny * 0.8, 0.6));
            const far = body.shade(Qt.vector3d(nx, ny, -0.15));
            const g = ctx.createLinearGradient((p1.x + p2.x) / 2, (p1.y + p2.y) / 2,
                                               (p3.x + p4.x) / 2, (p3.y + p4.y) / 2);
            g.addColorStop(0, near);
            g.addColorStop(0.25, body.shade(Qt.vector3d(nx, ny, 0.1)));
            g.addColorStop(1, far);

            ctx.beginPath();
            ctx.moveTo(p1.x, p1.y);
            ctx.lineTo(p2.x, p2.y);
            ctx.lineTo(p3.x, p3.y);
            ctx.lineTo(p4.x, p4.y);
            ctx.closePath();
            ctx.fillStyle = g;
            ctx.fill();
            // Closes the hairline gaps between facets.
            ctx.strokeStyle = g;
            ctx.lineWidth = 0.8;
            ctx.stroke();
        }

        // The seam of a moulded shell, half way back.
        if (body.seam) {
            ctx.lineWidth = Math.max(1, body.depth * 0.06);
            ctx.strokeStyle = Qt.rgba(0, 0, 0, 0.35);
            ctx.beginPath();
            let drawing = false;
            for (let i = 0; i <= ring.length; ++i) {
                const a = ring[i % ring.length];
                const n = body.rotated(Qt.vector3d(a.nx, a.ny, 0));
                const p = body.seen(a.x, a.y, back * 0.5);
                if (n.z > 0.0001) {
                    if (!drawing) {
                        ctx.moveTo(p.x, p.y);
                        drawing = true;
                    } else {
                        ctx.lineTo(p.x, p.y);
                    }
                } else {
                    drawing = false;
                }
            }
            ctx.stroke();
        }

        // The face's edge, where it turns towards the light.
        for (let i = 0; i < ring.length; ++i) {
            const a = ring[i];
            const b = ring[(i + 1) % ring.length];
            const n = body.rotated(Qt.vector3d((a.nx + b.nx) / 2, (a.ny + b.ny) / 2, 0.5).normalized());
            const facing = n.x * body.light.x + n.y * body.light.y + n.z * body.light.z;
            if (facing <= 0.55) {
                continue;
            }
            const p1 = body.seen(a.x, a.y, 0);
            const p2 = body.seen(b.x, b.y, 0);
            ctx.beginPath();
            ctx.moveTo(p1.x, p1.y);
            ctx.lineTo(p2.x, p2.y);
            ctx.lineWidth = Math.max(1, body.depth * 0.07);
            ctx.strokeStyle = Qt.rgba(1, 1, 1, Math.min(0.75, (facing - 0.55) * 1.8));
            ctx.stroke();
        }
    }
}
