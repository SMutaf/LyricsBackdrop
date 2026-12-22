import QtQuick

import "linestyle.js" as LineStyle

// The line being sung typed out, cut into strips and pasted down, white on
// black and none of them quite straight. How each lies comes from its words,
// so the same line is always pasted the same way. It belongs to the fanzine
// and is not offered for words on the wallpaper.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null
    readonly property real unit: root.words && root.words.cardUnit ? root.words.cardUnit : 1

    visible: host !== null

    readonly property string text: root.lyrics
                                   ? LineStyle.lineAt(root.lyrics, Math.max(0, root.lyrics.activeLineIndex)).trim() : ""

    FontMetrics {
        id: type

        font.family: root.words ? root.words.fontFamily : ""
        font.weight: root.words ? root.words.fontWeight : Font.Normal
        font.pixelSize: root.words ? root.words.fontSizePx : 20
    }

    // Broken as a typist would, a row filled before the next is begun, in no
    // more rows than there is room for.
    readonly property var set: {
        // How wide a text is is asked, not told: read again when the face it is
        // asked of changes.
        void (type.font.family + type.font.pixelSize + type.height);
        if (!root.words || root.text === "" || root.width <= 0) {
            return { rows: [], size: 10 };
        }
        const pieces = LineStyle.piecesOf(root.text);
        const room = root.width - 78 * root.unit;
        let size = root.words.fontSizePx;
        const smallest = size * 0.55;
        for (;;) {
            const k = size / root.words.fontSizePx;
            const rows = [];
            let row = "";
            let fits = true;
            for (const piece of pieces.list) {
                const longer = row === "" ? piece : row + pieces.between + piece;
                if (type.advanceWidth(longer) * k <= room) {
                    row = longer;
                } else {
                    if (row !== "") {
                        rows.push(row);
                    }
                    row = piece;
                    fits = fits && type.advanceWidth(piece) * k <= room;
                }
            }
            rows.push(row);
            if ((fits && rows.length <= root.words.maxWrappedRows) || size <= smallest) {
                return { rows: rows.slice(0, root.words.maxWrappedRows), size: Math.max(6, Math.round(size)) };
            }
            size = Math.max(smallest, size * 0.95);
        }
    }

    readonly property real tall: Math.round(root.set.size * 1.0 + 18 * root.unit)

    Repeater {
        model: root.set.rows

        Item {
            id: strip

            required property string modelData
            required property int index

            readonly property var lie: LineStyle.randoms(root.text + strip.index, 2)

            x: Math.round((strip.index % 2 === 1 ? 26 + 20 * strip.lie[0] : 8 + 6 * strip.lie[0]) * root.unit)
            y: Math.round((root.height - root.set.rows.length * root.tall) / 2 + strip.index * root.tall)
            width: Math.min(root.width - strip.x, Math.round(label.implicitWidth + 32 * root.unit))
            height: root.tall - Math.round(1 * root.unit)
            rotation: (strip.index % 2 === 1 ? 1 : -1) * (0.5 + 0.9 * strip.lie[1])

            // Pasted down one after another.
            property real come: root.host.moves && root.words.durationMs > 0 ? 0 : 1
            opacity: strip.come
            scale: 1 + (1 - strip.come) * 0.06

            SequentialAnimation {
                running: root.host.moves && root.words.durationMs > 0
                PauseAnimation { duration: strip.index * 90 }
                NumberAnimation {
                    target: strip
                    property: "come"
                    from: 0
                    to: 1
                    duration: root.words.durationMs * 0.5
                    easing.type: Easing.OutCubic
                }
            }

            Rectangle {
                x: 0
                y: Math.max(1, Math.round(2.5 * root.unit))
                width: parent.width
                height: parent.height
                color: "black"
                opacity: 0.28
                antialiasing: true
            }
            Rectangle {
                anchors.fill: parent
                color: "#121212"
                antialiasing: true
            }
            Text {
                id: label
                objectName: "lineLabel"

                x: Math.round(16 * root.unit)
                width: parent.width - x
                // The face sits high in its own line.
                y: Math.round((parent.height - implicitHeight) / 2 + root.set.size * 0.06)
                text: strip.modelData
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: root.host.activeColor
                font.family: type.font.family
                font.weight: type.font.weight
                font.pixelSize: root.set.size
            }
        }
    }
}
