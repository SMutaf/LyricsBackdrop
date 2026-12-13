import QtQuick

// The line set like a small poster: a few words large, the rest smaller.
//
// Which words are picked out is decided by the words themselves — the longer
// ones carry the line — so the same line is always set the same way and
// nothing jumps about between frames. The line is broken into rows of roughly
// equal length, which is what keeps it reading as a block rather than as a
// sentence that happened to wrap.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property string currentText: {
        if (!lyrics) {
            return "";
        }

        const index = Math.max(0, lyrics.activeLineIndex);
        return index < lyrics.lines.length ? lyrics.lines[index] : "";
    }

    // The line as rows of words, each row a string. Worked out when the line
    // changes rather than on every frame: nothing about it moves.
    readonly property var rows: {
        const pieces = root.currentText.split(/\s+/).filter(function (piece) {
            return piece.length > 0;
        });

        if (pieces.length === 0) {
            return [];
        }

        // Two rows for a short line, three for a long one, so a poster is
        // always a block rather than a column of single words.
        const wanted = pieces.length <= 3 ? 1 : (pieces.length <= 7 ? 2 : 3);
        const perRow = Math.ceil(pieces.length / wanted);

        const out = [];
        for (let at = 0; at < pieces.length; at += perRow) {
            out.push(pieces.slice(at, at + perRow).join(" "));
        }

        return out;
    }

    // The longest row carries the line, so it is the one set large.
    readonly property int leading: {
        let best = 0;
        for (let index = 1; index < root.rows.length; ++index) {
            if (root.rows[index].length > root.rows[best].length) {
                best = index;
            }
        }
        return best;
    }

    Column {
        id: block

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter

        // A block taller than the box -- three rows in a short card -- is
        // set smaller as a whole, rather than cut at the top and the foot.
        scale: block.height > root.height && block.height > 0 ? root.height / block.height : 1.0

        spacing: Math.round(root.words ? root.words.lineSpacingPx * 0.4 : 0)

        Repeater {
            model: root.rows

            delegate: StyledLine {
                required property string modelData
                required property int index

                width: block.width

                words: root.words
                text: modelData

                color: index === root.leading ? root.host.activeColor
                                              : root.words.inactiveColor

                // Two sizes and two weights, which is as much as a line of
                // words can carry before it stops being one thing.
                pixelSize: index === root.leading
                           ? Math.round(root.words.fontSizePx * root.words.activeScale * 1.35)
                           : Math.round(root.words.fontSizePx * root.words.inactiveScale)
                weight: index === root.leading
                        ? Math.min(900, root.words.fontWeight + 200)
                        : root.words.fontWeight

                opacity: index === root.leading ? 1.0 : root.words.inactiveOpacity

                fitsWidth: true
                smallestPixelSize: Math.max(10, Math.round(root.words.fontSizePx * 0.5))

                Behavior on opacity {
                    enabled: root.host.animationsEnabled && root.host.fadesWords
                             && root.words.durationMs > 0
                    NumberAnimation {
                        duration: root.words.durationMs
                        easing.type: root.host.easingType
                    }
                }
            }
        }
    }
}
