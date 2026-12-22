import QtQuick
import QtQuick.Shapes

import "../card_specs.js" as Specs
import "../dotletters.js" as Dots
import "linestyle.js" as LineStyle

// The line being sung put up on a board that has rows of its own: a theatre's
// marquee, whose letters stand on rails, or lamps on a grid. The rows are as
// far apart as the board's are, wherever the letters would sooner be, and on
// a grid every letter stands on whole lamps. It belongs to those cards and is
// not offered for words on the wallpaper.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null
    readonly property var own: root.words && root.words.card ? root.words.card : ({})
    readonly property real unit: root.words && root.words.cardUnit ? root.words.cardUnit : 1

    visible: host !== null
    clip: true

    readonly property bool turkish: root.lyrics !== null && Specs.isTurkish(root.lyrics.lines.join(" "))
    readonly property string text: {
        if (!root.lyrics) {
            return "";
        }
        const line = LineStyle.lineAt(root.lyrics, Math.max(0, root.lyrics.activeLineIndex)).trim();
        return root.own.capitals === true ? Specs.capitals(line, root.turkish) : line;
    }

    // The lamps, where there are any, and from one row to the next.
    readonly property real grid: root.words && root.words.cardGrid ? root.words.cardGrid : 0
    readonly property real step: root.grid > 0 ? root.grid * 16
                                               : Math.round((root.own.step !== undefined ? root.own.step : 100) * root.unit)
    readonly property int most: root.words ? Math.max(1, root.words.maxWrappedRows) : 1
    readonly property real tracking: root.own.tracking !== undefined ? root.own.tracking : 0

    function onGrid(n) {
        return root.grid > 0 ? Math.round(n / root.grid) * root.grid : Math.round(n);
    }

    FontMetrics {
        id: type

        font.family: root.words ? root.words.fontFamily : ""
        font.weight: root.words ? root.words.fontWeight : Font.Normal
        font.pixelSize: root.words ? root.words.fontSizePx : 20
    }

    // Lamps have one size, so a line too long for letters of the face is put up
    // in the board's small ones, a lamp to a stroke, on rows closer together. A
    // word longer than the board is broken. Null where there are no such
    // letters for it.
    function inSmall(text) {
        const wide = text => {
            const set = Dots.set(text, 1);
            return set === null ? Infinity : set.columns * root.grid;
        };
        if (Dots.set(text, 1) === null) {
            return null;
        }
        const list = [];
        for (let word of LineStyle.wordsOf(text)) {
            while (wide(word) > root.width && word.length > 1) {
                let part = word.length - 1;
                while (part > 1 && wide(word.slice(0, part)) > root.width) {
                    part -= 1;
                }
                list.push(word.slice(0, part));
                word = word.slice(part);
            }
            list.push(word);
        }
        const pieces = { list: list, between: " " };
        const most = Math.max(1, Math.floor(root.height / (root.smallStep * root.grid)));
        let rows = [];
        for (let count = 1; count <= most; ++count) {
            rows = LineStyle.evenRows(pieces, count, wide);
            if (Math.max(...rows.map(wide)) <= root.width) {
                return rows;
            }
        }
        // More than the board holds: full rows, and the last one cut short.
        rows = [];
        let row = "";
        for (const piece of list) {
            const longer = row === "" ? piece : row + " " + piece;
            if (wide(rows.length === most - 1 ? longer + "..." : longer) <= root.width) {
                row = longer;
            } else if (rows.length === most - 1) {
                row += "...";
                break;
            } else {
                rows.push(row);
                row = piece;
            }
        }
        rows.push(row);
        return rows;
    }
    readonly property int smallStep: 12

    // As few rows as hold it, broken evenly; and where even all of them do not,
    // smaller letters.
    readonly property var set: {
        const none = { rows: [], size: type.font.pixelSize, small: false };
        // How wide a text is is asked, not told: read again when the face it is
        // asked of changes.
        void (type.font.family + type.font.pixelSize + type.height);
        if (!root.words || root.text === "" || root.width <= 0) {
            return none;
        }
        const pieces = LineStyle.piecesOf(root.text);
        // Letters as wide as they are tall fill their row to the edge, and on
        // lamps the rows are only just apart.
        const size = Math.round(root.words.fontSizePx * (root.grid > 0 && pieces.between === "" ? 0.8 : 1));
        const wide = text => type.advanceWidth(text) * size / type.font.pixelSize + size * root.tracking * text.length;
        let rows = [];
        let widest = 0;
        for (let count = 1; count <= root.most; ++count) {
            rows = LineStyle.evenRows(pieces, count, wide);
            widest = Math.max(...rows.map(wide));
            if (widest <= root.width || count >= pieces.list.length) {
                break;
            }
        }
        if (widest <= root.width) {
            return { rows: rows, size: size, small: false };
        }
        const small = root.grid > 0 ? root.inSmall(Specs.capitals(root.text, root.turkish)) : null;
        return small !== null ? { rows: small, size: size, small: true }
                              : { rows: rows, size: Math.max(8, Math.floor(size * root.width / widest)), small: false };
    }

    property var before: ({ rows: [], size: 10, small: false })
    property real roll: 1
    property var shown: ({ rows: [], size: 10, small: false })
    onSetChanged: {
        root.before = root.shown;
        root.shown = root.set;
        if (root.host && root.host.moves && root.words.durationMs > 0) {
            rolling.restart();
        }
    }
    Component.onCompleted: root.shown = root.set
    NumberAnimation {
        id: rolling

        target: root
        property: "roll"
        from: 0
        to: 1
        duration: root.words ? Math.min(600, root.words.durationMs) : 0
        easing.type: Easing.InOutQuad
    }

    component Rows: Item {
        id: rows

        property var put: ({ rows: [], size: 10, small: false })
        property bool sung: true

        width: root.width
        height: root.height

        Repeater {
            model: rows.put.small ? [] : rows.put.rows

            Text {
                required property string modelData
                required property int index

                objectName: rows.sung ? "lineLabel" : ""

                x: root.onGrid(Math.max(0, (root.width - Math.min(root.width, implicitWidth)) / 2))
                // On lamps a row's letters stand on its twelfth.
                y: root.grid > 0
                   ? root.onGrid((root.height - rows.put.rows.length * root.step) / 2) + index * root.step
                     + 12 * root.grid - baselineOffset
                   : index * root.step + Math.round((root.step - implicitHeight) / 2)
                width: Math.min(implicitWidth, root.width)
                text: modelData
                textFormat: Text.PlainText
                elide: Text.ElideRight
                color: root.host.activeColor
                font.family: type.font.family
                font.weight: type.font.weight
                font.pixelSize: rows.put.size
                font.letterSpacing: root.tracking * rows.put.size
                // On lamps each of the face's pixels is one, and none is half one.
                font.hintingPreference: Font.PreferNoHinting
            }
        }

        Repeater {
            model: rows.put.small ? rows.put.rows : []

            Shape {
                id: letters

                required property string modelData
                required property int index
                readonly property var set: Dots.set(letters.modelData, root.grid)
                readonly property real step: root.smallStep * root.grid

                x: root.onGrid(Math.max(0, (root.width - letters.width) / 2))
                // The marks over a letter are in the lamps above it.
                y: root.onGrid((root.height - rows.put.rows.length * letters.step) / 2) + letters.index * letters.step
                   + 3 * root.grid
                width: letters.set !== null ? letters.set.columns * root.grid : 0
                height: 7 * root.grid

                ShapePath {
                    strokeWidth: -1
                    fillColor: root.host.activeColor
                    PathSvg { path: letters.set !== null ? letters.set.path : "" }
                }
            }
        }
    }

    // On lamps the new line rolls up over the old one, a lamp at a time; on a
    // sign the letters are changed for others.
    Rows {
        put: root.before
        sung: false
        visible: root.roll < 1
        y: root.grid > 0 ? -root.onGrid(root.roll * root.height) : 0
        opacity: root.grid > 0 ? 1 : Math.max(0, 1 - root.roll * 2)
    }
    Rows {
        put: root.shown
        y: root.grid > 0 ? root.onGrid((1 - root.roll) * root.height) : 0
        opacity: root.grid > 0 ? 1 : Math.max(0, root.roll * 2 - 1)
    }
}
