import QtQuick
import "linestyle.js" as LineStyle

// A line written out on a strip of paper and gone over with a highlighter:
// when the line starts, one stroke of the accent runs along it in half a
// second, row by row if it wraps. The paper is what the words read against.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property real pad: line.font.pixelSize * 0.45

    readonly property int basePx: Math.max(14, Math.round(root.host.lineHeight))

    FontMetrics {
        id: measure
        font.family: line.font.family
        font.weight: Font.Medium
        font.pixelSize: root.basePx
    }

    // As large as the paper and its rows fit in the box at: a long word in
    // a narrow box ran out past the paper, and three rows in a short one
    // were cut at the top and the foot.
    readonly property int fittedPx: LineStyle.fitSize(measure, root.currentText, root.basePx,
                                                      {width: root.width, height: root.height, rows: 3,
                                                       lineHeight: 1.25, padAcross: 0.9, padDown: 0.9})

    // Dark words on a light paper, light ones on a dark.
    readonly property color ink: (0.299 * root.host.paperColor.r + 0.587 * root.host.paperColor.g
                                  + 0.114 * root.host.paperColor.b) > 0.5 ? "#1a1a1a" : "#f4f1ea"

    // Where each row of the wrapped line lies, taken from the layout.
    property var rows: []
    property var laidOut: []
    // How far along its rows the stroke has gone.
    property real stroke: 1.0

    onCurrentTextChanged: {
        root.laidOut = [];
        if (root.host.moves) {
            sweep.restart();
        } else {
            root.stroke = 1.0;
        }
    }

    function publish() {
        root.rows = root.laidOut.slice();
    }

    Rectangle {
        id: paper

        anchors.verticalCenter: parent.verticalCenter
        x: root.words.textAlignment === "left" ? 0
           : (root.words.textAlignment === "right" ? root.width - paper.width : (root.width - paper.width) / 2)
        width: Math.min(root.width, line.contentWidth + root.pad * 2)
        height: Math.min(root.height, line.contentHeight + root.pad * 2)
        visible: root.currentText !== ""
        color: Qt.rgba(root.host.paperColor.r, root.host.paperColor.g, root.host.paperColor.b, 0.93)

        Repeater {
            model: root.rows

            Rectangle {
                required property var modelData

                x: root.pad + modelData.x
                y: root.pad + modelData.y + modelData.height * 0.4
                width: modelData.width * root.stroke
                height: modelData.height * 0.5
                radius: 3
                color: Qt.rgba(root.host.accentColor.r, root.host.accentColor.g, root.host.accentColor.b, 0.5)
            }
        }

        Text {
            id: line
            objectName: "lineLabel"

            x: root.pad
            y: root.pad
            width: root.width - root.pad * 2
            text: root.currentText
            color: root.ink
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
            font.pixelSize: root.fittedPx
            font.family: root.words.fontFamily !== "" ? root.words.fontFamily : "Playfair Display"
            font.weight: Font.Medium
            lineHeight: 1.25

            onLineLaidOut: row => {
                const width = row.implicitWidth !== undefined ? row.implicitWidth : row.width;
                // A fresh layout starts at its first row: rows left from an
                // earlier one, at a larger size, would be marked where
                // there are no longer any words.
                const rows = row.number === 0 ? [] : root.laidOut.slice();
                rows[row.number] = { "x": row.x, "y": row.y, "width": width, "height": row.height };
                root.laidOut = rows;
                Qt.callLater(root.publish);
            }
        }
    }

    SequentialAnimation {
        id: sweep
        PropertyAction { target: root; property: "stroke"; value: 0 }
        PauseAnimation { duration: root.host.timed(120) }
        NumberAnimation { target: root; property: "stroke"; to: 1; duration: root.host.timed(500) }
    }
}
