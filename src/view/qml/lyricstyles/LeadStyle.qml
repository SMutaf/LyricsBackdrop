import QtQuick
import QtQuick.Effects

import "linestyle.js" as LineStyle

// The line being sung set large, over as many rows as it needs, and the ones
// before and after it small either side: the way a music player shows a
// song's words. It belongs to the cards made round it and is not offered for
// words on the wallpaper.
//
// Each line is set twice, large and small, for the two break into different
// rows; when its turn comes the small one gives way to the large as it grows,
// and the lines round it move over to make room. How large either is, how
// many of them there are and whether the small ones are out of focus is the
// card's to say, in card_specs.js.
//
// A line is shown whole or not at all: one that would not fit in the room the
// large one leaves stays away rather than being cut through.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    // What the card asks besides: see card_specs.js.
    readonly property var own: root.words && root.words.card ? root.words.card : ({})
    readonly property real unit: root.words && root.words.cardUnit ? root.words.cardUnit : 1
    readonly property var halos: root.own.halos !== undefined ? root.own.halos : []

    visible: host !== null
    clip: root.own.loose !== true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property int above: root.words ? root.words.linesAbove : 0
    readonly property int below: root.words ? root.words.linesBelow : 0
    readonly property real gap: root.words ? root.words.lineSpacingPx : 0

    readonly property int largePx: root.words ? Math.max(8, Math.round(root.words.fontSizePx * root.words.activeScale)) : 20
    readonly property int smallPx: root.words ? Math.max(8, Math.round(root.words.fontSizePx * root.words.inactiveScale)) : 14
    readonly property real leading: root.words && root.words.leading !== undefined ? root.words.leading : 0.87
    readonly property real tracking: root.words && root.words.tracking !== undefined ? root.words.tracking : 0
    readonly property real blurred: root.words && root.words.softness !== undefined ? root.words.softness : 0

    // Type that is cut for each size by itself, as the system's own is, is
    // asked for its cut for large sizes. Any other has no such thing to ask.
    readonly property var cut: ({ "opsz": 36, "wght": root.words ? root.words.fontWeight : 400 })
    readonly property int lighter: root.own.lighter !== undefined ? root.own.lighter
                                   : root.words ? root.words.fontWeight : 400
    readonly property var smallCut: ({ "opsz": 36, "wght": root.lighter })

    // As large as the first, the others run on from it as one text, and are
    // set exactly as it is.
    readonly property bool asLarge: root.smallPx >= root.largePx

    readonly property real smallLeading: root.asLarge ? root.leading : Math.min(1, root.leading * 1.03)

    // How strong the small lines are. The setting for it is the one every
    // style has, which is low as it comes; a card says how strong its own are
    // at that, and the setting goes from nothing to all of it round there.
    readonly property real quiet: {
        const asked = root.words ? Math.max(0, Math.min(1, root.words.inactiveOpacity)) : 0.3;
        const usual = root.words && root.words.quietAt !== undefined ? root.words.quietAt : 0.66;
        return Math.pow(asked, Math.log(usual) / Math.log(0.3));
    }

    readonly property int across: !root.words || root.words.textAlignment === "left" ? Text.AlignLeft
                                  : root.words.textAlignment === "right" ? Text.AlignRight : Text.AlignHCenter
    readonly property int grownFrom: root.across === Text.AlignLeft ? Item.TopLeft
                                     : root.across === Text.AlignRight ? Item.TopRight : Item.Top

    // With less motion asked for the lines change where they stand, and the
    // host fades the new ones in: see LyricStyleHost.
    readonly property bool fades: root.host !== null && root.host.moves && root.words.durationMs > 0
    readonly property bool slides: root.fades && root.host.movesColumn
    readonly property bool grows: root.slides && root.host.scalesLines

    FontMetrics {
        id: largeType

        font.family: !root.words || root.words.fontFamily === "" ? Qt.application.font.family : root.words.fontFamily
        font.weight: root.words ? root.words.fontWeight : Font.Normal
        font.variableAxes: root.cut
        font.pixelSize: root.largePx
    }
    FontMetrics {
        id: smallType

        font.family: largeType.font.family
        font.weight: root.lighter
        font.variableAxes: root.smallCut
        font.pixelSize: root.smallPx
    }

    // How many rows a small line may take: two where there is room for that
    // on every side with the large one at its tallest, otherwise one.
    readonly property int smallRows: {
        const lines = root.above + root.below;
        if (lines <= 0 || !root.words) {
            return 1;
        }
        const left = root.height - root.words.maxWrappedRows * largeType.height * root.leading - lines * root.gap;
        return left / lines >= smallType.height * root.leading * 2 ? 2 : 1;
    }

    // The largest size a line can be set at. Written without spaces, as some
    // languages are, it breaks between any two letters and not only between
    // words, and is measured so.
    function sizeFor(type, text, size, rows, smallest) {
        const unspaced = /[\u3040-\u30ff\u3400-\u9fff\uf900-\ufaff]/.test(text);
        const box = {
            width: root.width,
            height: root.height > 0 ? root.height : undefined,
            rows: rows,
            lineHeight: root.leading,
            smallest: Math.round(size * smallest)
        };
        if (unspaced) {
            box.gap = 0;
        }
        const pieces = unspaced ? text.replace(/([\u3000-\u30ff\u3400-\u9fff\uf900-\uffef])/g, "$1 ") : text;
        return Math.max(8, Math.floor(LineStyle.fitSize(type, pieces, size, box)));
    }

    // How many rows a line takes, set at this size and broken where the room
    // ends. A word wider than the room goes on in the next row.
    function rowsAt(type, text, size) {
        void (type.font.family + type.height);
        if (size <= 0 || type.font.pixelSize <= 0 || root.width <= 0) {
            return 1;
        }
        const wide = root.widthAt(type, size);
        const pieces = LineStyle.piecesOf(text);
        const space = pieces.between === "" ? 0 : wide(" ");
        let rows = 1;
        let used = 0;
        for (const piece of pieces.list) {
            const next = wide(piece);
            if (used > 0 && used + space + next > root.width) {
                rows += 1;
                used = next;
            } else {
                used += (used > 0 ? space : 0) + next;
            }
            while (used > root.width) {
                rows += 1;
                used -= root.width;
            }
        }
        return rows;
    }

    function widthAt(type, size) {
        const k = size / type.font.pixelSize;
        return text => type.advanceWidth(text) * k + Math.max(0, root.tracking) * size * text.length;
    }

    // What to leave empty beside a line over several rows, so that they come out
    // alike in length and none is left with one word on it. For the cards laid
    // out on a sheet of their own, whose lines stand as a headline does.
    function evenPad(type, text, size) {
        void (type.font.family + type.height);
        if (root.own.sheet === undefined || size <= 0 || type.font.pixelSize <= 0) {
            return 0;
        }
        const rows = root.rowsAt(type, text, size);
        if (rows < 2) {
            return 0;
        }
        const wide = root.widthAt(type, size);
        const widest = Math.max(...LineStyle.evenRows(LineStyle.piecesOf(text), rows, wide).map(wide));
        return Math.max(0, Math.floor(root.width - widest * 1.03));
    }

    function plain(text) {
        return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
    }

    // Whether the lines are on their way to where they are put. Off, they are
    // simply there.
    property bool travelling: false

    function tallOf(index, sung) {
        const line = repeater.itemAt(index);
        return line ? (index === sung ? line.largeHeight : line.smallHeight) : 0;
    }

    // Puts every line near the one being sung where it belongs.
    function arrange(animated) {
        if (!root.words || repeater.count === 0 || root.height <= 0) {
            return;
        }
        const sung = Math.min(root.activeIndex, repeater.count - 1);
        const tall = root.tallOf(sung, sung);
        const reserve = smallType.height * root.leading + root.gap;

        // What stands above it. Where there is no line yet its room is kept,
        // so that the first line of a song starts where the others will.
        let over = 0;
        for (let k = 1; k <= root.above; ++k) {
            over += sung - k >= 0 ? root.tallOf(sung - k, sung) + root.gap : reserve;
        }
        let under = 0;
        for (let k = 1; k <= root.below; ++k) {
            under += sung + k < repeater.count ? root.tallOf(sung + k, sung) + root.gap : 0;
        }
        const wanted = root.words.leadMiddle === true ? (root.height - tall + over - under) / 2 : over;
        const top = Math.max(0, Math.min(wanted, root.height - tall));

        // With the next line alone under it, that line has all the room there
        // is left, over as many rows as it may take; it keeps them when its own
        // turn comes, being on its way out by then.
        if (root.own.quietRows !== undefined) {
            const left = root.height - top - tall - root.gap;
            const fit = Math.max(1, Math.min(root.own.quietRows,
                                             Math.floor(left / Math.max(1, smallType.height * root.smallLeading) + 0.04)));
            for (let i = sung + 1; i < Math.min(repeater.count, sung + root.below + 3); ++i) {
                const line = repeater.itemAt(i);
                if (line) {
                    line.smallRows = fit;
                }
            }
        }

        root.travelling = animated && root.slides;
        let y = top;
        for (let i = sung; i < Math.min(repeater.count, sung + root.below + 3); ++i) {
            const line = repeater.itemAt(i);
            if (line) {
                line.settle(y, i === sung || y + root.tallOf(i, sung) <= root.height + Math.max(2, smallType.height * 0.08));
            }
            y += root.tallOf(i, sung) + root.gap;
        }
        y = top;
        for (let i = sung - 1; i >= Math.max(0, sung - root.above - 2); --i) {
            y -= root.tallOf(i, sung) + root.gap;
            const line = repeater.itemAt(i);
            if (line) {
                line.settle(y, y >= -2);
            }
        }
    }

    function arrangeSoon() {
        Qt.callLater(root.arrange, false);
    }

    property int lastIndex: -1
    onActiveIndexChanged: {
        // A jump about the song is a cut: the lines there have not been drawn.
        root.arrange(Math.abs(root.activeIndex - root.lastIndex) <= 1);
        root.lastIndex = root.activeIndex;
    }
    onHeightChanged: root.arrangeSoon()
    onWidthChanged: root.arrangeSoon()
    onGapChanged: root.arrangeSoon()
    Component.onCompleted: {
        root.lastIndex = root.activeIndex;
        root.arrange(false);
    }

    Repeater {
        id: repeater

        model: root.lyrics ? root.lyrics.lines : []

        onItemAdded: root.arrangeSoon()

        delegate: Item {
            id: row

            required property string modelData
            required property int index

            readonly property int distance: row.index - root.activeIndex
            readonly property bool sung: row.distance === 0
            // Drawn one line before it is needed, so that it is there to move.
            readonly property bool near: row.distance >= -root.above - 2 && row.distance <= root.below + 2
            readonly property bool shown: row.distance >= -root.above && row.distance <= root.below

            readonly property real largeHeight: near && loader.item ? loader.item.largeHeight : 0
            readonly property real smallHeight: near && loader.item ? loader.item.smallHeight : 0
            onLargeHeightChanged: root.arrangeSoon()
            onSmallHeightChanged: root.arrangeSoon()

            property int smallRows: root.smallRows
            property real place: 0
            property bool whole: true

            function settle(where, fits) {
                row.whole = fits;
                row.place = where;
            }

            // The further from the line being sung, the later it is there.
            Behavior on place {
                enabled: root.travelling
                NumberAnimation {
                    duration: root.words.durationMs + Math.min(3, Math.abs(row.distance)) * 50
                    easing.type: root.host.easingType
                }
            }

            // From nought, one of the others, to one, the line being sung.
            property real lead: row.sung ? 1 : 0
            Behavior on lead {
                enabled: root.fades
                NumberAnimation { duration: root.words.durationMs; easing.type: Easing.InOutQuad }
            }

            y: row.place
            width: root.width
            height: row.sung ? row.largeHeight : row.smallHeight

            opacity: row.shown && row.whole ? 1 : 0
            visible: opacity > 0.001
            Behavior on opacity {
                enabled: root.fades
                NumberAnimation { duration: root.words.durationMs; easing.type: Easing.OutQuad }
            }

            // Written by hand it comes letter by letter, a while after the one
            // before it has gone; otherwise it is all there at once.
            property real written: 1
            readonly property bool writes: root.own.writes === true && root.fades
            onSungChanged: {
                if (row.sung && row.writes) {
                    row.written = 0;
                    pen.restart();
                } else {
                    pen.stop();
                    row.written = 1;
                }
            }
            SequentialAnimation {
                id: pen

                PauseAnimation { duration: root.words ? root.words.durationMs * 0.4 : 0 }
                NumberAnimation {
                    target: row
                    property: "written"
                    from: 0
                    to: 1
                    duration: Math.min(1400, 240 + row.modelData.length * 26)
                }
            }

            Loader {
                id: loader

                active: row.near
                width: parent.width

                sourceComponent: Item {
                    readonly property real largeHeight: large.contentHeight
                    readonly property real smallHeight: small.contentHeight
                    // Broken into the same rows, the one can turn into the
                    // other in full view. Otherwise they part quickly, or for
                    // a moment there are two texts over each other.
                    readonly property bool alike: large.lineCount === small.lineCount

                    // The light the line gives off, or the shade behind it.
                    Repeater {
                        model: root.halos

                        MultiEffect {
                            required property var modelData

                            // [colour, how far, how far down, how strong]
                            y: modelData[2] * root.unit
                            width: large.width
                            height: large.height
                            source: large
                            visible: large.visible
                            opacity: large.opacity * modelData[3]
                            transformOrigin: root.grownFrom
                            scale: large.scale

                            blurEnabled: true
                            blur: 1
                            blurMax: Math.max(2, Math.min(64, Math.round(modelData[1] * root.unit)))
                            colorization: 1
                            // In the card's colour where that has been changed.
                            colorizationColor: root.host.card !== null && root.host.card.ownColour === true
                                               ? root.host.card.keyed(modelData[0], true) : modelData[0]
                        }
                    }

                    Text {
                        id: large
                        objectName: "lineLabel"

                        readonly property int size: root.sizeFor(largeType, row.modelData, root.largePx,
                                                                 root.words.maxWrappedRows, 0.55)

                        width: parent.width
                        readonly property real spare: root.evenPad(largeType, row.modelData, large.size)
                        leftPadding: root.across === Text.AlignLeft ? 0
                                     : root.across === Text.AlignRight ? large.spare : Math.floor(large.spare / 2)
                        rightPadding: large.spare - leftPadding
                        // What is not written yet has its place kept.
                        readonly property bool whole: row.written >= 1
                        readonly property int until: Math.ceil(row.modelData.length * row.written)

                        text: large.whole ? row.modelData
                              : root.plain(row.modelData.slice(0, large.until)) + "<font color=\"#00000000\">"
                                + root.plain(row.modelData.slice(large.until)) + "</font>"
                        textFormat: large.whole ? Text.PlainText : Text.StyledText
                        color: root.host.activeColor

                        visible: opacity > 0.001
                        opacity: row.writes ? (row.sung ? (row.lead > 0.4 ? 1 : 0) : Math.max(0, (row.lead - 0.6) / 0.4))
                                 : parent.alike ? Math.min(1, row.lead / 0.7)
                                              : Math.max(0, Math.min(1, (row.lead - 0.45) / 0.4))
                        transformOrigin: root.grownFrom
                        scale: root.grows ? root.smallPx / root.largePx
                                            + (1 - root.smallPx / root.largePx) * row.lead : 1

                        horizontalAlignment: root.across
                        wrapMode: Text.Wrap
                        // As small as it may be and still too long, it runs
                        // on for a row or two in the room its size has left.
                        maximumLineCount: {
                            const most = Math.max(1, root.words.maxWrappedRows);
                            const room = Math.floor(root.height / Math.max(1, largeType.height * root.leading
                                                                               * large.size / root.largePx));
                            return Math.max(most, Math.min(most + 2, room, root.rowsAt(largeType, row.modelData, large.size)));
                        }
                        elide: Text.ElideRight
                        lineHeight: root.leading

                        font.family: largeType.font.family
                        font.weight: largeType.font.weight
                        font.variableAxes: root.cut
                        font.letterSpacing: root.tracking * large.size
                        font.pixelSize: large.size
                    }

                    // Out of focus, it is drawn through a blur, on a sheet a
                    // little larger than it so that the blur has no edge.
                    Item {
                        id: sheet

                        readonly property real pad: root.blurred > 0 ? Math.ceil(root.smallPx * 0.4) : 0

                        x: -pad
                        y: -pad
                        width: parent.width + pad * 2
                        height: small.contentHeight * 1.2 + pad * 2

                        visible: opacity > 0.001
                        opacity: root.quiet * (parent.alike ? Math.min(1, (1 - row.lead) / 0.7)
                                                            : Math.max(0, Math.min(1, (0.5 - row.lead) / 0.4)))
                        transformOrigin: root.grownFrom
                        scale: root.grows ? 1 + (root.largePx / root.smallPx - 1) * row.lead : 1

                        layer.enabled: root.blurred > 0
                        layer.effect: MultiEffect {
                            blurEnabled: true
                            blurMax: 16
                            blur: root.blurred
                        }

                        Text {
                            id: small

                            readonly property int size: root.sizeFor(smallType, row.modelData, root.smallPx,
                                                                     row.smallRows,
                                                                     !root.asLarge ? 0.8
                                                                     : row.smallRows < (root.own.quietRows || 1) ? 0.55 : 0.7)

                            x: sheet.pad
                            y: sheet.pad
                            width: root.width
                            readonly property real spare: root.evenPad(smallType, row.modelData, small.size)
                            leftPadding: root.across === Text.AlignLeft ? 0
                                         : root.across === Text.AlignRight ? small.spare : Math.floor(small.spare / 2)
                            rightPadding: small.spare - leftPadding
                            text: row.modelData
                            textFormat: Text.PlainText
                            color: root.words.inactiveColor

                            horizontalAlignment: root.across
                            wrapMode: Text.Wrap
                            maximumLineCount: row.smallRows
                            elide: Text.ElideRight
                            lineHeight: root.smallLeading

                            font.family: smallType.font.family
                            font.weight: smallType.font.weight
                            font.variableAxes: root.smallCut
                            font.letterSpacing: root.tracking * (root.asLarge ? 1 : 0.5) * small.size
                            font.pixelSize: small.size
                        }
                    }
                }
            }
        }
    }
}
