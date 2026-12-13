import QtQuick
import ".."

// The lyrics as a list that scrolls, with the current line held in place.
//
// The column travels behind the current line rather than the line travelling
// up the box, which is what keeps the words the eye is reading where the eye
// already is. It is the only style that needs no word timing, so it is also
// what a file with no timestamps falls back to.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    clip: true
    visible: host !== null


    // Where in the box the current line is held.
    //
    // A row for each line shown above it, or as much as those lines really
    // take when one of them runs to two rows -- so a long line on its way out
    // is shown whole rather than cut through by the box's top -- as long as
    // the current line still fits under them.
    readonly property real holdAt: {
        if (!host) {
            return 0;
        }
        const rows = host.words.linesAbove * host.rowHeight;
        const current = column.activeItem;
        if (!current || !host.synced || host.words.linesAbove <= 0) {
            return rows;
        }
        let above = 0;
        for (let k = 1; k <= host.words.linesAbove; ++k) {
            const line = repeater.itemAt(column.activeIndex - k);
            if (line) {
                above += line.height + column.spacing;
            }
        }
        return Math.max(rows, Math.min(above, root.height - current.height));
    }

    // There is something above or below only when the column reaches past the
    // box, and an edge with nothing beyond it is not faded: the first line of
    // an unsynced song is the start of the words, not a line on its way out.
    readonly property real fadeTopPx: column.y < -0.5 ? root.words.edgeFadePx : 0
    readonly property real fadeBottomPx: column.y + column.height > height + 0.5
                                         ? root.words.edgeFadePx : 0

    // The box's own top and bottom, in the column's coordinates, which is
    // where each line knows its position.
    readonly property real viewTop: -column.y
    readonly property real viewBottom: -column.y + height

    Column {
        id: column

        objectName: "lyricsColumn"

        width: parent.width
        spacing: root.words ? root.words.lineSpacingPx : 0

        // Before the first timestamp there is no current line, so the first
        // line leads and the song appears to be about to start. Unsynced
        // lyrics have no current line at all, and start at the top of the box.
        readonly property int activeIndex: (root.host && root.host.synced)
                                           ? Math.max(root.lyrics.activeLineIndex, 0)
                                           : 0
        readonly property var activeItem: repeater.count > 0
                                          ? repeater.itemAt(Math.min(activeIndex,
                                                                     repeater.count - 1))
                                          : null

        y: {
            if (!root.host || !root.host.synced) {
                return 0;
            }
            return column.activeItem ? root.holdAt - column.activeItem.y : root.holdAt;
        }

        Behavior on y {
            enabled: root.host && root.host.animationsEnabled && root.host.movesColumn
                     && root.words.durationMs > 0
            NumberAnimation {
                duration: root.words.durationMs
                easing.type: root.host.easingType
            }
        }

        Repeater {
            id: repeater

            model: root.lyrics ? root.lyrics.lines : []

            delegate: LyricsLine {
                required property string modelData
                required property int index

                lineText: modelData
                distance: index - column.activeIndex

                // Unsynced lyrics have no line to pick out, so every line is
                // drawn as the current one would be.
                isActive: !root.host.synced || distance === 0

                // How many rows are worth building at all. One more than the
                // box holds, so a line fades in at the edge rather than
                // appearing there.
                withinWindow: root.host.synced
                              ? (distance <= 0
                                 ? -distance <= root.words.linesAbove + 1
                                 : distance <= root.words.linesBelow + 1)
                              : index <= root.host.visibleLines

                words: root.words
                activeColor: root.host.activeColor
                animationsEnabled: root.host.animationsEnabled
                fadesWords: root.host.fadesWords
                scalesLines: root.host.scalesLines
                easingType: root.host.easingType

                viewTop: root.viewTop
                viewBottom: root.viewBottom
                fadeTopPx: root.fadeTopPx
                fadeBottomPx: root.fadeBottomPx
            }
        }
    }
}
