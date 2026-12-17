import QtQuick

// A line of words, drawn the way the document asks.
//
// Font, alignment, wrapping and the edge all come from the lyrics layer, so a
// style built out of these looks like the rest of the words without knowing
// how any of it was decided. What a style adds is the text and the colour,
// and, where it wants to pick words out, markup instead of plain text.
Item {
    id: root

    required property var words
    required property string text

    // Markup drawn in place of the text when it is not empty, for a style
    // that colours one word differently from the next. The plain text is
    // still what the shadow behind it is drawn from.
    property string markup: ""

    property color color: words.activeColor
    property int pixelSize: words.fontSizePx
    property int weight: words.fontWeight
    property int rows: words.maxWrappedRows

    // For a style that wants one line as large as it will go: the text is
    // shrunk to fit the width rather than wrapped or cut. A line too long to
    // fit even at the smallest size -- a long line on a narrow card -- is
    // broken over two rows instead, at a size the two rows hold, so that it
    // is never cut off at the box's edge.
    property bool fitsWidth: false
    property int smallestPixelSize: 10

    // On a card every line is one row, the layouts' rows being a row high:
    // shrunk to fit the card's width, to half its size at the most, and cut
    // short with an ellipsis past that, never broken into rows that would
    // run over the next line or out of the card.
    readonly property bool cardRow: root.words.fitRow === true

    // How tall the line may be, or nought for as tall as it likes. A style
    // that gives the line a box of its own says how much of it there is, and
    // the words are then set no larger than fits: a box dragged down to one
    // row cut a line that broke over three in half.
    property real room: 0

    // The words measured at the size asked for, to work out what fits.
    FontMetrics {
        id: measure

        font.family: label.font.family
        font.weight: root.weight
        font.pixelSize: Math.max(1, root.pixelSize)
    }

    // The largest size, no larger than the one asked for, at which the line
    // breaks into no more than `most` rows of the width, no word on its own
    // is wider than the width -- a word cannot be broken, so one too long
    // ran out past the side of a narrow box -- and the rows are no taller
    // than the room. Worked out from the words' own widths, broken the way
    // the text will break them, rather than by trying sizes on the text.
    function fittedSize(most) {
        const base = Math.max(1, root.pixelSize);
        const width = root.width;
        if (width <= 0 || root.text.trim() === "") {
            return base;
        }
        const all = root.text.trim().split(/\s+/);
        const widths = all.map(word => measure.advanceWidth(word));
        const space = measure.advanceWidth(" ");
        const rowHeight = measure.height;
        // Smaller than a style's own smallest where the box is too short
        // for that: small words are better than words cut in half.
        const smallest = Math.min(base, root.room > 0 ? 8 : root.smallestPixelSize);

        let size = base;
        for (let tries = 0; tries < 60; ++tries) {
            const k = size / base;
            let rows = 1;
            let used = 0;
            let fits = true;
            for (const w of widths) {
                const word = w * k;
                if (word > width) {
                    fits = false;
                    break;
                }
                if (used === 0) {
                    used = word;
                } else if (used + space * k + word <= width) {
                    used += space * k + word;
                } else {
                    rows += 1;
                    used = word;
                }
            }
            fits = fits && rows <= Math.max(1, most)
                   && (root.room <= 0 || rows * rowHeight * k <= root.room);
            if (fits || size <= smallest) {
                return Math.max(smallest, Math.floor(size));
            }
            size = Math.max(smallest, size * 0.94);
        }
        return Math.max(smallest, Math.floor(size));
    }

    // One row as large as the room lets it be.
    readonly property int roomPixelSize: root.room > 0 && measure.height > 0
                                         ? Math.max(Math.min(8, root.pixelSize),
                                                    Math.min(root.pixelSize,
                                                             Math.floor(root.pixelSize * root.room / measure.height)))
                                         : root.pixelSize

    TextMetrics {
        id: natural

        text: root.text
        font.family: label.font.family
        font.weight: root.weight
        font.pixelSize: root.pixelSize
    }

    readonly property bool tooLong: !root.cardRow && root.fitsWidth && root.width > 0 && root.pixelSize > 0
                                    && natural.advanceWidth * root.smallestPixelSize / root.pixelSize > root.width
    readonly property bool oneRow: root.cardRow || (root.fitsWidth && !root.tooLong)

    // Two rows lose a little to where the words break.
    readonly property int brokenPixelSize: root.tooLong
                                           ? Math.max(10, Math.min(root.pixelSize,
                                                                   Math.floor(root.pixelSize * root.width * 1.75
                                                                              / Math.max(1, natural.advanceWidth))))
                                           : root.pixelSize

    // What the words ended up being drawn in, for a style that has to
    // measure them to put something beside them.
    readonly property alias font: label.font

    implicitWidth: label.implicitWidth
    implicitHeight: label.implicitHeight

    height: label.height

    // A second copy of the words behind the first, offset by a pixel or two.
    // A blur would be recomputed on every frame; this is drawn once and
    // cached by the scene graph.
    Text {
        objectName: "lineShadow"

        x: root.words.shadowOffsetPx
        y: root.words.shadowOffsetPx
        width: label.width

        visible: root.words.textEffect === "shadow" && root.words.shadowOffsetPx > 0
                 && root.words.shadowOpacity > 0
        opacity: root.words.shadowOpacity

        text: label.text
        textFormat: label.textFormat
        font: label.font
        color: root.words.shadowColor

        horizontalAlignment: label.horizontalAlignment
        wrapMode: label.wrapMode
        maximumLineCount: label.maximumLineCount
        elide: label.elide

        // Shrunk to fit the same way as the words, or it is drawn at the
        // full size behind them and runs out past the box.
        fontSizeMode: label.fontSizeMode
        minimumPixelSize: label.minimumPixelSize
    }

    Text {
        id: label

        objectName: "lineLabel"

        width: parent.width

        text: root.markup === "" ? root.text : root.markup
        textFormat: root.markup === "" ? Text.PlainText : Text.StyledText
        color: root.color

        // An outline is drawn around the words instead of behind them, which
        // is what carries a light colour over a light wallpaper.
        style: root.words.textEffect === "outline" ? Text.Outline : Text.Normal
        styleColor: Qt.rgba(root.words.shadowColor.r,
                            root.words.shadowColor.g,
                            root.words.shadowColor.b,
                            root.words.shadowOpacity)

        font.family: root.words.fontFamily === ""
                     ? Qt.application.font.family
                     : root.words.fontFamily
        font.pixelSize: root.cardRow ? root.pixelSize
                        : root.oneRow ? root.roomPixelSize
                        : root.fittedSize(root.tooLong ? Math.max(2, root.rows) : root.rows)
        font.weight: root.weight

        horizontalAlignment: root.words.textAlignment === "left"
                             ? Text.AlignLeft
                             : (root.words.textAlignment === "right"
                                ? Text.AlignRight : Text.AlignHCenter)

        wrapMode: root.oneRow ? Text.NoWrap : Text.WordWrap
        maximumLineCount: root.oneRow ? 1 : root.tooLong ? Math.max(2, root.rows) : root.rows
        elide: root.cardRow || !root.oneRow ? Text.ElideRight : Text.ElideNone

        fontSizeMode: root.oneRow ? Text.HorizontalFit : Text.FixedSize
        minimumPixelSize: root.cardRow ? Math.max(10, Math.round(root.pixelSize * 0.5))
                                       : root.smallestPixelSize
    }
}
