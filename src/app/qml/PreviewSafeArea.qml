import QtQuick

// The room the words are not allowed into, hatched.
//
// Shown while the box is being dragged and at no other time: somebody who
// has just hit a wall is owed an explanation, and somebody who has not is
// owed a clean preview.
Canvas {
    id: root

    // In pixels of the real screen, as the document holds them.
    property int leftPx: 0
    property int topPx: 0
    property int rightPx: 0
    property int bottomPx: 0

    // The lines are drawn at screen scale and shrink with everything else,
    // so they are sized for what they will look like once scaled.
    property real lineSpacing: 26

    onLeftPxChanged: requestPaint()
    onTopPxChanged: requestPaint()
    onRightPxChanged: requestPaint()
    onBottomPxChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d");
        ctx.reset();

        hatch(ctx, 0, 0, root.leftPx, root.height);
        hatch(ctx, 0, 0, root.width, root.topPx);
        hatch(ctx, root.width - root.rightPx, 0, root.rightPx, root.height);
        hatch(ctx, 0, root.height - root.bottomPx, root.width, root.bottomPx);
    }

    function hatch(ctx, x, y, bandWidth, bandHeight) {
        if (bandWidth <= 0 || bandHeight <= 0) {
            return;
        }

        ctx.save();

        ctx.beginPath();
        ctx.rect(x, y, bandWidth, bandHeight);
        ctx.clip();

        ctx.fillStyle = "#1affffff";
        ctx.fillRect(x, y, bandWidth, bandHeight);

        ctx.strokeStyle = "#40ffffff";
        ctx.lineWidth = 3;

        // Diagonals, from beyond one corner to beyond the other, so the
        // band is covered however tall or wide it is.
        ctx.beginPath();
        for (let at = x - bandHeight; at < x + bandWidth; at += root.lineSpacing) {
            ctx.moveTo(at, y + bandHeight);
            ctx.lineTo(at + bandHeight, y);
        }
        ctx.stroke();

        ctx.restore();
    }
}
