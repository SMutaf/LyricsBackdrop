import QtQuick

// Words set round a circle, the way they are on a record's label: over its
// middle, or under it. A letter at a time, so not in writing whose letters
// join. What is too long to go round is set smaller, and only then cut short.
Item {
    id: arc

    property string text: ""
    property real radius: 60
    // How far round it may go, in degrees.
    property real most: 200
    property bool under: false
    property color color: "white"
    property alias font: metrics.font
    property real spaced: 0

    FontMetrics { id: metrics }

    readonly property var set: {
        void (metrics.font.family + metrics.font.pixelSize + metrics.height);
        const joined = /[\u0600-\u08ff\u0900-\u0dff\u0e00-\u0eff\ufb50-\ufeff]/;
        if (arc.radius <= 0 || joined.test(arc.text)) {
            return { letters: [], scale: 1 };
        }
        const room = arc.most * Math.PI / 180 * arc.radius;
        const length = s => s.reduce((sum, c) => sum + metrics.advanceWidth(c) + arc.spaced, 0);
        let signs = Array.from(arc.text.normalize("NFC"));
        let full = length(signs);
        const scale = Math.max(0.66, Math.min(1, room / Math.max(1, full)));
        while (signs.length > 2 && full * scale > room) {
            signs = signs.slice(0, signs[signs.length - 1] === "\u2026" ? -2 : -1).concat("\u2026");
            full = length(signs);
        }
        const letters = [];
        let at = -full / 2;
        for (const sign of signs) {
            const wide = metrics.advanceWidth(sign) + arc.spaced;
            letters.push({ sign: sign, turn: (at + wide / 2) * scale / arc.radius * 180 / Math.PI });
            at += wide;
        }
        return { letters: letters, scale: scale };
    }

    Repeater {
        model: arc.set.letters

        Item {
            required property var modelData

            rotation: arc.under ? -modelData.turn : modelData.turn

            Text {
                x: -implicitWidth / 2
                // Standing on the circle, or hanging in it.
                y: arc.under ? arc.radius - baselineOffset : -arc.radius - baselineOffset
                scale: arc.set.scale
                transformOrigin: Item.Center
                text: parent.modelData.sign
                textFormat: Text.PlainText
                color: arc.color
                font: metrics.font
            }
        }
    }
}
