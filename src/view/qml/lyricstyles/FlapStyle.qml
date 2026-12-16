import QtQuick

// The line being sung on a split-flap board, the kind that used to hang in
// stations and airports: a grid of tiles, one letter each, every tile split
// across its middle.
//
// When the line changes the tiles flap through a few other letters before
// landing on theirs, each a different number of times, so the new line
// settles across the board in a ripple rather than all at once; a tile that
// already shows its letter stays still. The line is broken at spaces onto as
// many rows as it needs, each row centred.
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

    // On a card the board is the card's room for the words, and its tiles
    // are as large as three rows of at least fourteen letters let them be:
    // sized from the words' type, a card's small type made a board of a
    // hundred empty tiles with the line lost in the middle of it.
    readonly property real tileHeight: !root.words ? 40
                                       : root.words.fitRow === true
                                         ? Math.max(8, Math.min(root.height * 0.31,
                                                                root.width / (14 * 0.69)))
                                         : root.words.fontSizePx * root.words.activeScale * 1.35
    readonly property real tileWidth: root.tileHeight * 0.62
    readonly property real gap: Math.max(2, root.tileHeight * 0.07)
    readonly property int columns: Math.max(4, Math.floor((root.width + root.gap) / (root.tileWidth + root.gap)))
    readonly property int rows: Math.max(1, Math.min(4, Math.floor((root.height + root.gap) / (root.tileHeight + root.gap))))

    // What the tiles flap through on their way.
    readonly property string alphabet: "ABCDEFGHIJKLMNOPRSTUVYZÇĞİÖŞÜ0123456789"

    // The letter each tile is to show, and the one it shows now.
    property var targets: []
    property var shown: []
    property var flips: []

    // The line laid out on the board: broken at spaces, each row centred,
    // in capitals.
    function layout(text) {
        const out = [];
        for (let i = 0; i < root.columns * root.rows; ++i) {
            out.push(" ");
        }
        const all = text.toLocaleUpperCase().trim().split(/\s+/).filter(w => w.length > 0);
        const lines = [];
        let line = "";
        for (const word of all) {
            const longer = line === "" ? word : line + " " + word;
            if (longer.length <= root.columns || line === "") {
                line = longer.slice(0, root.columns);
            } else {
                lines.push(line);
                line = word.slice(0, root.columns);
            }
        }
        if (line !== "") {
            lines.push(line);
        }
        const used = Math.min(lines.length, root.rows);
        const first = Math.floor((root.rows - used) / 2);
        for (let r = 0; r < used; ++r) {
            const text = lines[r];
            const start = Math.floor((root.columns - text.length) / 2);
            for (let c = 0; c < text.length; ++c) {
                out[(first + r) * root.columns + start + c] = text[c];
            }
        }
        return out;
    }

    function update(animated) {
        const next = root.layout(root.currentText);
        root.targets = next;
        if (!animated) {
            root.shown = next.slice();
            root.flips = next.map(() => 0);
            return;
        }
        const was = root.shown.length === next.length ? root.shown : next.map(() => " ");
        root.shown = was.slice();
        root.flips = next.map((letter, i) => letter === was[i] ? 0 : 2 + ((i * 7 + i % 5) % 6));
        ticker.restart();
    }

    onCurrentTextChanged: root.update(root.host.animationsEnabled && root.words.durationMs > 0)
    onColumnsChanged: root.update(false)
    onRowsChanged: root.update(false)
    Component.onCompleted: root.update(false)

    Timer {
        id: ticker

        interval: 55
        repeat: true
        onTriggered: {
            const shown = root.shown.slice();
            const flips = root.flips.slice();
            let busy = false;
            for (let i = 0; i < flips.length; ++i) {
                if (flips[i] > 1) {
                    flips[i] -= 1;
                    shown[i] = root.alphabet[(i * 13 + flips[i] * 7 + shown[i].charCodeAt(0)) % root.alphabet.length];
                    busy = true;
                } else if (flips[i] === 1) {
                    flips[i] = 0;
                    shown[i] = root.targets[i];
                    busy = true;
                }
            }
            root.shown = shown;
            root.flips = flips;
            if (!busy) {
                ticker.stop();
            }
        }
    }

    // The line as plain words, unseen: the tiles are pictures of letters,
    // and this is what a screen reader, or anything else looking for the
    // words, finds.
    Text {
        objectName: "lineLabel"
        width: root.width
        text: root.currentText
        opacity: 0
        elide: Text.ElideRight
    }

    Grid {
        anchors.centerIn: parent
        columns: root.columns
        spacing: root.gap

        Repeater {
            model: root.columns * root.rows

            Item {
                id: tile

                required property int index

                readonly property string letter: root.shown.length > tile.index ? root.shown[tile.index] : " "

                width: root.tileWidth
                height: root.tileHeight

                // The flap coming down darkens the top half for a moment.
                onLetterChanged: flap.restart()

                Rectangle {
                    anchors.fill: parent
                    radius: root.tileWidth * 0.08
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: "#2a2a2c" }
                        GradientStop { position: 0.49; color: "#1f1f21" }
                        GradientStop { position: 0.51; color: "#161617" }
                        GradientStop { position: 1.0; color: "#111112" }
                    }
                }

                Text {
                    anchors.centerIn: parent
                    text: tile.letter
                    // The tiles are black whatever is behind them, so their
                    // letters are light: a card of paper's dark ink is not.
                    color: root.host.activeColor.hslLightness < 0.45 ? "#f2efe6" : root.host.activeColor
                    font.family: "Bahnschrift"
                    font.weight: Font.DemiBold
                    font.pixelSize: Math.round(root.tileHeight * 0.66)
                }

                Rectangle {
                    id: shade

                    width: parent.width
                    height: parent.height / 2
                    radius: root.tileWidth * 0.08
                    color: "black"
                    opacity: 0
                }

                NumberAnimation {
                    id: flap

                    target: shade
                    property: "opacity"
                    from: 0.55
                    to: 0
                    duration: 90
                }

                // The split across the middle.
                Rectangle {
                    y: parent.height / 2 - height / 2
                    width: parent.width
                    height: Math.max(1, root.tileHeight * 0.025)
                    color: "#050505"
                }
            }
        }
    }
}
