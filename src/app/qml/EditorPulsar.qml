import QtQuick

// The stack of sound lines across the top of the window: each line one
// moment of what is playing, the newest at the front, the older ones
// stepping back up the stack. The window's one musical ornament.
//
// It moves only while the placeholder song is playing in a preview somebody
// can see, a dozen times a second. The rest of the time it is a still
// picture of the last few moments and costs nothing.
Canvas {
    id: root

    // Whether it should be taking in new moments.
    property bool live: false

    // How loud each part of the sound is just now, from 0 to 1.
    property real bass: 0
    property real mid: 0
    property real treble: 0

    property int lines: 9
    readonly property int points: 64

    EditorPalette { id: ui }

    // Oldest first. Each a row of heights from 0 to 1 across the width.
    property var history: []
    property int tick: 0

    // One moment as a row of heights: a hump in the middle as tall as the
    // sound is loud, roughened by the treble, the way a pulse looks when it
    // is drawn as a line.
    function moment(seed, level, rough) {
        const row = [];
        for (let i = 0; i < root.points; ++i) {
            const x = i / (root.points - 1);
            const hump = Math.exp(-Math.pow((x - 0.5) / 0.16, 2));
            const grain = Math.sin(i * 0.9 + seed * 1.7) * Math.sin(i * 0.23 + seed)
                          + 0.5 * Math.sin(i * 1.45 - seed * 2.1);
            const edge = 0.08 * Math.abs(Math.sin(i * 2.3 + seed * 0.7));
            row.push(Math.max(0, hump * level * (0.65 + rough * grain)) + edge);
        }
        return row;
    }

    function step() {
        const level = Math.min(1, 0.25 + root.bass * 0.8 + root.mid * 0.5);
        const rough = 0.25 + Math.min(0.6, root.treble * 1.2);
        const next = root.history.slice(1);
        next.push(root.moment(++root.tick, level, rough));
        root.history = next;
        root.requestPaint();
    }

    // A still picture to begin with, so the top of the window is never
    // empty while nothing is playing.
    Component.onCompleted: {
        const rows = [];
        for (let k = 0; k < root.lines; ++k) {
            rows.push(root.moment(k * 3 + 1, 0.55 + 0.35 * Math.sin(k * 1.3), 0.45));
        }
        root.history = rows;
        root.tick = root.lines * 3;
    }

    Timer {
        interval: 80
        repeat: true
        running: root.live && root.visible
        onTriggered: root.step()
    }

    // The ink and the paper change with the mode.
    Connections {
        target: ui
        function onDarkChanged() { root.requestPaint(); }
    }

    onPaint: {
        const ctx = getContext("2d");
        ctx.reset();

        const rows = root.history;
        const count = rows.length;
        if (count === 0) {
            return;
        }

        const top = 8;
        const gap = (height - top - 6) / count;
        const peak = gap * 3.2;

        for (let k = 0; k < count; ++k) {
            const row = rows[k];
            const base = top + gap * (k + 1);

            ctx.beginPath();
            for (let i = 0; i < row.length; ++i) {
                const x = width * i / (row.length - 1);
                const y = base - row[i] * peak;
                if (i === 0) {
                    ctx.moveTo(x, y);
                } else {
                    ctx.lineTo(x, y);
                }
            }

            // The paper under each line hides the ones behind it.
            ctx.lineTo(width, height + 2);
            ctx.lineTo(0, height + 2);
            ctx.closePath();
            ctx.fillStyle = ui.window;
            ctx.fill();

            ctx.beginPath();
            for (let j = 0; j < row.length; ++j) {
                const px = width * j / (row.length - 1);
                const py = base - row[j] * peak;
                if (j === 0) {
                    ctx.moveTo(px, py);
                } else {
                    ctx.lineTo(px, py);
                }
            }
            ctx.globalAlpha = 0.3 + 0.7 * (k + 1) / count;
            ctx.strokeStyle = ui.text;
            ctx.lineWidth = 0.9;
            ctx.stroke();
            ctx.globalAlpha = 1.0;
        }
    }
}
