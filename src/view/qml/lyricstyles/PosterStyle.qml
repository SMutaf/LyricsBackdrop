import QtQuick

// The line being sung set as a typographic poster: its words broken into a
// few rows, each row as large as the box lets it be, heavy and light rows by
// turns, in capitals and set tight.
//
// The whole line arrives at once -- this is a line, not words being sung one
// by one -- but its rows settle in a breath apart, top to bottom, so it
// reads as being set rather than switched on.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property string currentText: {
        if (!root.lyrics) {
            return "";
        }
        const index = Math.max(0, root.lyrics.activeLineIndex);
        return index < root.lyrics.lines.length ? root.lyrics.lines[index] : "";
    }

    // The line broken into rows: about as many as a poster wants for its
    // length, filled word by word so no row is much longer than the others.
    function rowsOf(text) {
        const all = text.trim().split(/\s+/).filter(w => w.length > 0);
        if (all.length === 0) {
            return [];
        }
        const letters = all.join(" ").length;
        const count = Math.max(1, Math.min(4, Math.min(all.length, Math.round(Math.sqrt(letters / 4.5)))));
        const each = letters / count;
        const rows = [];
        let row = "";
        for (const word of all) {
            const longer = row === "" ? word : row + " " + word;
            if (row !== "" && longer.length > each * 1.15 && rows.length < count - 1) {
                rows.push(row);
                row = word;
            } else {
                row = longer;
            }
        }
        rows.push(row);
        return rows;
    }

    property var rows: []

    onCurrentTextChanged: {
        if (!root.host.animationsEnabled || root.words.durationMs <= 0) {
            root.rows = root.rowsOf(root.currentText);
            return;
        }
        change.restart();
    }

    Component.onCompleted: root.rows = root.rowsOf(root.currentText)

    SequentialAnimation {
        id: change

        NumberAnimation { target: poster; property: "opacity"; to: 0.0; duration: Math.round(root.words.durationMs * 0.3) }
        ScriptAction { script: root.rows = root.rowsOf(root.currentText) }
        PropertyAction { target: poster; property: "opacity"; value: 1.0 }
    }

    Column {
        id: poster

        anchors.verticalCenter: parent.verticalCenter
        width: parent.width

        // On a card the box is the card's own, and short: the rows share
        // all of it, rather than keeping room for rows that are not there.
        readonly property real slot: root.rows.length > 0
                                     ? root.height / Math.max(root.words.fitRow === true ? 1.15 : 2.4,
                                                              root.rows.length)
                                     : root.height

        Repeater {
            model: root.rows

            Text {
                id: row
                objectName: "lineLabel"

                required property string modelData
                required property int index

                readonly property bool heavy: row.index % 2 === 0
                // The spacing between the letters, as a share of their size,
                // so that it shrinks with them: kept to the row's height, it
                // stayed as wide when a row was shrunk to fit a narrow box,
                // and the row ran out past the sides.
                readonly property real spread: row.heavy ? -0.009 : 0.036

                TextMetrics {
                    id: hundred
                    text: row.modelData
                    font.family: row.font.family
                    font.weight: row.font.weight
                    font.capitalization: Font.AllUppercase
                    font.pixelSize: 100
                    font.letterSpacing: 100 * row.spread
                }

                // As large as the row's height allows, and no wider than the
                // box.
                readonly property int size: Math.max(8, Math.min(Math.round(row.height * 1.1),
                                                                 Math.floor(100 * row.width * 0.97
                                                                            / Math.max(1, hundred.advanceWidth))))

                width: poster.width
                height: poster.slot * (row.heavy ? 1.0 : 0.82)

                text: row.modelData
                color: root.host.activeColor
                opacity: 0
                horizontalAlignment: root.words.textAlignment === "left" ? Text.AlignLeft
                                     : (root.words.textAlignment === "right" ? Text.AlignRight : Text.AlignHCenter)
                verticalAlignment: Text.AlignVCenter

                fontSizeMode: Text.Fit
                minimumPixelSize: 8
                font.pixelSize: row.size
                font.family: root.words.fontFamily === "" ? Qt.application.font.family : root.words.fontFamily
                font.weight: row.heavy ? Font.Black : Font.Light
                font.capitalization: Font.AllUppercase
                font.letterSpacing: row.size * row.spread

                style: root.words.textEffect === "outline" ? Text.Outline
                       : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
                styleColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                    root.words.shadowColor.b, root.words.shadowOpacity)

                transform: Translate { id: drop; y: 0 }

                // Each row settles in a breath after the one above it.
                Component.onCompleted: {
                    if (!root.host.animationsEnabled || root.words.durationMs <= 0) {
                        row.opacity = 1;
                        return;
                    }
                    settle.start();
                }

                SequentialAnimation {
                    id: settle

                    PropertyAction { target: drop; property: "y"; value: poster.slot * 0.18 }
                    PauseAnimation { duration: row.index * 70 }
                    ParallelAnimation {
                        NumberAnimation { target: row; property: "opacity"; to: 1; duration: Math.round(root.words.durationMs * 0.7) }
                        NumberAnimation { target: drop; property: "y"; to: 0; duration: Math.round(root.words.durationMs * 0.7); easing.type: Easing.OutCubic }
                    }
                }
            }
        }
    }
}
