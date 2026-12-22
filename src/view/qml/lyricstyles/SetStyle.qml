import QtQuick

import "../card_specs.js" as Specs
import "linestyle.js" as LineStyle

// The line being sung set as a poster is: broken into rows, and every row as
// wide as the measure, so that a short one is set large and a long one small.
// How many rows is whichever fills the room best. It belongs to the cards that
// are posters and is not offered for words on the wallpaper, where Poster is.
//
// One of the rows may stand in a block of the ink, the letters left out of it.
//
// The rows come one after another, a breath apart, as they are pulled from the
// press; with less movement asked for they are simply there, and the host
// fades them in.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null
    readonly property var own: root.words && root.words.card ? root.words.card : ({})
    readonly property real unit: root.words && root.words.cardUnit ? root.words.cardUnit : 1

    visible: host !== null
    clip: true

    readonly property string text: {
        if (!root.lyrics) {
            return "";
        }
        const line = LineStyle.lineAt(root.lyrics, Math.max(0, root.lyrics.activeLineIndex)).trim();
        return root.own.capitals === true ? Specs.capitals(line, root.turkish) : line;
    }
    readonly property bool turkish: root.lyrics !== null && Specs.isTurkish(root.lyrics.lines.join(" "))

    readonly property real leading: root.own.leading !== undefined ? root.own.leading : 1
    readonly property real tracking: root.own.tracking !== undefined ? root.own.tracking : 0
    readonly property real gap: (root.own.gap !== undefined ? root.own.gap : 0) * root.unit

    FontMetrics {
        id: hundred

        font.family: root.words ? root.words.fontFamily : ""
        font.weight: root.words ? root.words.fontWeight : Font.Normal
        font.pixelSize: 100
    }

    function wide(text) {
        return hundred.advanceWidth(text) + 100 * root.tracking * text.length;
    }

    // Where a row's letters begin and end from the top of its place, for a size
    // of one: a dot or a breve over a capital stands above it, a tail hangs
    // under it. The row in a block has the block's edge round that.
    function inkOf(text, boxed) {
        const seat = (100 * root.leading - hundred.height) / 2 + hundred.ascent;
        const ink = hundred.tightBoundingRect(text);
        const over = (seat + ink.y) / 100;
        const under = (seat + ink.y + ink.height) / 100;
        return boxed ? { over: Math.min(0, over - 0.08), under: Math.max(root.leading, under + 0.05) }
                     : { over: over, under: under };
    }

    // Puts rows of these sizes one under another: as far apart as the leading
    // says, or as their letters need.
    function stack(inks, sizes) {
        const at = [];
        let y = 0;
        for (let i = 0; i < sizes.length; ++i) {
            const over = inks[i].over * sizes[i];
            if (i === 0) {
                y = Math.max(0, -over);
            } else {
                const last = at[i - 1];
                y = Math.max(last + sizes[i - 1] * root.leading + root.gap,
                             last + inks[i - 1].under * sizes[i - 1] + 0.05 * Math.min(sizes[i - 1], sizes[i]) - over);
            }
            at.push(y);
        }
        const end = sizes.length - 1;
        return { at: at, tall: at[end] + Math.max(root.leading, inks[end].under) * sizes[end] };
    }

    // The rows, each with its text, its size and how far down it stands, and
    // how tall they are together.
    readonly property var set: {
        // How wide a text is is asked, not told: read again when the face it is
        // asked of changes.
        void (hundred.font.family + hundred.font.pixelSize + hundred.height);
        let best = { rows: [], tall: 0 };
        if (!root.words || root.text === "" || root.width <= 0 || root.height <= 0) {
            return best;
        }
        const pieces = LineStyle.piecesOf(root.text);
        const largest = root.words.fontSizePx;
        let most = -1;
        for (let count = 1; count <= Math.min(root.words.maxWrappedRows, pieces.list.length); ++count) {
            const texts = LineStyle.evenRows(pieces, count, root.wide);
            const inks = texts.map((text, i) => root.inkOf(text, count > 1 && root.own.boxed === i));
            // The last hundredth is for a letter that leans out of its own width.
            const sizes = texts.map(text => Math.min(largest, 99 * root.width / Math.max(1, root.wide(text))));
            const under = cap => sizes.map(size => Math.min(size, cap));
            // Too tall, the largest rows give way first, so that the long ones
            // stay as wide as the measure.
            let cap = largest;
            if (root.stack(inks, sizes).tall > root.height) {
                let low = 4;
                for (let i = 0; i < 24; ++i) {
                    const middle = (low + cap) / 2;
                    if (root.stack(inks, under(middle)).tall > root.height) {
                        cap = middle;
                    } else {
                        low = middle;
                    }
                }
                cap = low;
            }
            const fitted = under(cap).map(size => Math.max(6, Math.floor(size)));
            // How much of the room the letters cover.
            const covered = texts.reduce((sum, text, i) => sum + fitted[i] * fitted[i] * root.wide(text), 0);
            if (covered > most * 1.02) {
                most = covered;
                const placed = root.stack(inks, fitted);
                best = { rows: texts.map((text, i) => ({ text: text, size: fitted[i], at: placed.at[i],
                                                         over: inks[i].over, under: inks[i].under })),
                         tall: placed.tall };
            }
        }
        return best;
    }

    Item {
        id: column

        y: Math.round((parent.height - height) / 2)
        width: parent.width
        height: root.set.tall

        Repeater {
            model: root.set.rows

            Item {
                id: row

                required property var modelData
                required property int index

                readonly property bool boxed: root.own.boxed === row.index && root.set.rows.length > 1

                y: Math.round(row.modelData.at)
                width: column.width
                height: Math.round(row.modelData.size * root.leading)

                property real come: root.host.moves && root.words.durationMs > 0 ? 0 : 1
                opacity: row.come
                transform: Translate { y: (1 - row.come) * row.height * 0.16 }

                SequentialAnimation {
                    running: root.host.moves && root.words.durationMs > 0
                    PauseAnimation { duration: row.index * 60 }
                    NumberAnimation {
                        target: row
                        property: "come"
                        from: 0
                        to: 1
                        duration: root.words.durationMs * 0.7
                        easing.type: Easing.OutCubic
                    }
                }

                Rectangle {
                    y: Math.round(row.modelData.over * row.modelData.size)
                    width: parent.width
                    height: Math.round((row.modelData.under - row.modelData.over) * row.modelData.size)
                    visible: row.boxed
                    color: root.host.activeColor
                }

                Text {
                    objectName: "lineLabel"

                    width: parent.width
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.modelData.text
                    textFormat: Text.PlainText
                    color: row.boxed && root.host.card !== null && root.host.card.wordsGround !== undefined
                           ? root.host.card.wordsGround : root.host.activeColor
                    horizontalAlignment: root.words.textAlignment === "left" ? Text.AlignLeft : Text.AlignHCenter
                    font.family: hundred.font.family
                    font.weight: hundred.font.weight
                    font.pixelSize: row.modelData.size
                    font.letterSpacing: root.tracking * row.modelData.size
                }
            }
        }
    }
}
