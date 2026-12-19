import QtQuick

// The line being sung on a split-flap board, the kind that used to hang in
// stations and airports: a grid of tiles, one letter each, every tile split
// across its middle.
//
// Drawn the way the boards work. Each tile is a drum of flaps in a fixed
// order, so a tile on its way to a letter turns through the letters before
// it in that order, not through any it likes: one a little ahead gets there
// in a couple of flaps, one far round takes longer. Every flap is the top
// half of the old letter falling forward on its hinge, in perspective and
// darkening as it turns from the light, uncovering the top of the next letter
// behind it and landing as that letter's bottom half with a small bounce.
// The tiles start in a sweep from the left, so the new line settles across
// the board in a ripple; a tile that already shows its letter stays still.
// The line is broken at spaces onto as many rows as it needs, each row
// centred.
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
    readonly property real wantedHeight: !root.words ? 40
                                         : root.words.fitRow === true
                                           ? Math.max(8, Math.min(root.height * 0.31,
                                                                  root.width / (14 * 0.69)))
                                           : root.words.fontSizePx * root.words.activeScale * 1.35
    // Never taller than the box with the tile's shadow under it, nor so
    // large that the four columns a board has at the least are wider than
    // it: a short or narrow box cut the tiles off at its edge.
    readonly property real tileHeight: Math.max(6, Math.min(root.wantedHeight, root.height / 1.04,
                                                            root.width / (4 * 0.62 + 3 * 0.07)))
    readonly property real tileWidth: root.tileHeight * 0.62
    readonly property real gap: Math.max(2, root.tileHeight * 0.07)
    readonly property real corner: root.tileWidth * 0.08
    readonly property int columns: Math.max(4, Math.floor((root.width + root.gap) / (root.tileWidth + root.gap)))
    readonly property int rows: Math.max(1, Math.min(4, Math.floor((root.height + root.gap) / (root.tileHeight + root.gap))))

    // The order of the flaps on every drum, blank first, as on the boards.
    readonly property string drum: " ABCÇDEFGĞHIİJKLMNOÖPQRSŞTUÜVWXYZ0123456789.,'!?-&:"

    // A tile never turns through more than this many flaps on its way: a
    // drum is long, and a line has to be readable while it is still sung.
    readonly property int longestTurn: 12

    // How long one flap takes to fall. The ones on the way are quick; the
    // one that lands on the letter is let fall a little slower, so the eye
    // catches it.
    readonly property real pace: root.host ? root.host.paceFor(1400) : 1
    readonly property int flapMs: 62 * root.pace
    readonly property int lastFlapMs: 130 * root.pace

    // The letter each tile is to show.
    property var targets: []

    // Whether the tiles turn to it or are simply set.
    property bool turning: false

    // What the tiles' letters are drawn in. The tiles are black whatever is
    // behind them, so their letters are light: a card of paper's dark ink is
    // not.
    readonly property color ink: root.host && root.host.activeColor.hslLightness >= 0.45
                                 ? root.host.activeColor : "#f2efe6"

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

    // The flaps a tile shows on its way from one letter to another, the
    // last of them the letter itself: round the drum in its order, the last
    // few only when the way round is long. A letter the drum does not hold
    // is reached after a few of the flaps before the blank.
    function route(from, to, seed) {
        if (from === to) {
            return [];
        }
        const n = root.drum.length;
        const j = root.drum.indexOf(to);
        if (j < 0) {
            const out = [];
            for (let k = 3; k > 0; --k) {
                out.push(root.drum[(n - k + seed) % n]);
            }
            out.push(to);
            return out;
        }
        const i = Math.max(0, root.drum.indexOf(from));
        const ahead = Math.min((j - i + n) % n, root.longestTurn);
        const out = [];
        for (let k = ahead - 1; k >= 0; --k) {
            out.push(root.drum[(j - k + n) % n]);
        }
        return out;
    }

    // A flap turned on its hinge, seen in perspective: turned by that
    // many degrees about the line across it at `hingeY`, a positive turn
    // bringing the part below the hinge towards the eye and a negative one
    // the part above it. Seen from a few tiles away, so a flap edge-on
    // still shows the depth it turns through.
    function hinge(degrees, hingeY) {
        const a = degrees * Math.PI / 180;
        const c = Math.cos(a);
        const s = Math.sin(a);
        const d = root.tileHeight * 3.5;
        const ox = root.tileWidth / 2;
        const oy = hingeY;
        return Qt.matrix4x4(1, -ox * s / d, 0, ox * s * oy / d,
                            0, c - oy * s / d, 0, oy - c * oy + s * oy * oy / d,
                            0, s, 1, -s * oy,
                            0, -s / d, 0, 1 + s * oy / d);
    }

    function update(animated) {
        root.turning = animated;
        root.targets = root.layout(root.currentText);
    }

    // Turning to the letter is what the board is, rather than motion laid
    // over it, so the tiles turn wherever anything animates at all.
    onCurrentTextChanged: root.update(root.host.animationsEnabled && root.words.durationMs > 0)
    onColumnsChanged: root.update(false)
    onRowsChanged: root.update(false)
    Component.onCompleted: root.update(false)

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

    // One half of a tile with its half of a letter: the face of a flap.
    component Half: Item {
        id: half

        property string letter: " "
        property bool upper: true
        // Inline components do not see the ids of the file round them, so
        // the board is handed in.
        property Item board: null

        visible: half.board !== null
        width: half.board ? half.board.tileWidth : 0
        height: half.board ? half.board.tileHeight / 2 : 0
        clip: true

        Rectangle {
            y: half.upper ? 0 : -half.height
            width: half.width
            height: half.board.tileHeight
            radius: half.board.corner
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#303033" }
                GradientStop { position: 0.48; color: "#232325" }
                GradientStop { position: 0.52; color: "#19191b" }
                GradientStop { position: 1.0; color: "#111113" }
            }
        }

        Text {
            y: half.upper ? 0 : -half.height
            width: half.width
            height: half.board.tileHeight
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            text: half.letter
            color: half.board.ink
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
            font.pixelSize: Math.round(half.board.tileHeight * 0.66)
        }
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

                readonly property int column: tile.index % root.columns
                readonly property int row: Math.floor(tile.index / root.columns)
                readonly property string target: root.targets.length > tile.index ? root.targets[tile.index] : " "

                // The letter showing whole, and the one the flap now
                // falling is uncovering.
                property string current: " "
                property string coming: " "

                // The flaps still to fall after this one.
                property var path: []

                // How far the falling flap has gone, from standing (nought)
                // through edge-on (a half) to lying on the bottom (one).
                property real turn: 1
                readonly property real degrees: tile.turn * 180
                property bool flipping: false

                // The landed flap's last little bounce, from one to nought.
                property real bounce: 0

                // How long before the first flap falls: a sweep from the
                // left and down, a little uneven, as no two drums on a real
                // board start quite together.
                property int wait: 0

                width: root.tileWidth
                height: root.tileHeight

                onTargetChanged: tile.go()

                function go() {
                    if (!root.turning) {
                        fall.stop();
                        settle.stop();
                        tile.path = [];
                        tile.current = tile.target;
                        tile.coming = tile.target;
                        tile.flipping = false;
                        tile.turn = 1;
                        tile.bounce = 0;
                        return;
                    }
                    const from = tile.flipping ? tile.coming : tile.current;
                    tile.path = root.route(from, tile.target, tile.index);
                    if (!tile.flipping && tile.path.length > 0) {
                        settle.stop();
                        tile.bounce = 0;
                        const jitter = ((tile.index * 7919) % 13) * 4;
                        tile.wait = tile.column * 22 + tile.row * 55 + jitter;
                        tile.step();
                    }
                }

                function step() {
                    if (tile.path.length === 0) {
                        tile.flipping = false;
                        return;
                    }
                    tile.coming = tile.path[0];
                    tile.path = tile.path.slice(1);
                    tile.turn = 0;
                    tile.flipping = true;
                    fall.restart();
                }

                function land() {
                    tile.current = tile.coming;
                    tile.wait = 0;
                    if (tile.path.length === 0) {
                        tile.flipping = false;
                        settle.restart();
                    } else {
                        Qt.callLater(tile.step);
                    }
                }

                SequentialAnimation {
                    id: fall

                    PauseAnimation { duration: tile.wait * root.pace }
                    NumberAnimation {
                        target: tile
                        property: "turn"
                        from: 0
                        to: 1
                        duration: tile.path.length === 0 ? root.lastFlapMs : root.flapMs
                        // Falling: slow off the top, quickest as it lands.
                        easing.type: Easing.InQuad
                    }
                    ScriptAction { script: tile.land() }
                }

                NumberAnimation {
                    id: settle

                    target: tile
                    property: "bounce"
                    from: 1
                    to: 0
                    duration: 160 * root.pace
                    easing.type: Easing.OutBounce
                }

                // The tile's own shadow on the board.
                Rectangle {
                    x: 0
                    y: Math.max(1, root.tileHeight * 0.03)
                    width: root.tileWidth
                    height: root.tileHeight
                    radius: root.corner
                    color: Qt.rgba(0, 0, 0, 0.45)
                }

                // The top of the next letter, uncovered as the flap in front
                // of it falls away, and in its shadow until it has.
                Half {
                    board: root
                    letter: tile.coming
                    upper: true

                    Rectangle {
                        anchors.fill: parent
                        color: "black"
                        opacity: tile.flipping ? 0.55 * Math.max(0, 1 - tile.turn * 2) : 0
                    }
                }

                // The bottom of the letter showing, which the flap lands on,
                // darkened by the flap's shadow as it comes down over it.
                Half {
                    board: root
                    y: root.tileHeight / 2
                    letter: tile.current
                    upper: false

                    Rectangle {
                        anchors.fill: parent
                        color: "black"
                        opacity: tile.flipping ? 0.45 * Math.sin(Math.min(1, tile.turn * 2) * Math.PI / 2) : 0
                    }
                }

                // The split across the middle, behind the falling flap.
                Rectangle {
                    y: root.tileHeight / 2 - height / 2
                    width: root.tileWidth
                    height: Math.max(1, root.tileHeight * 0.03)
                    color: "#030303"
                }

                // The flap falling: the top of the old letter, turning
                // forward on the hinge until it stands edge-on.
                Half {
                    board: root
                    visible: tile.flipping && tile.turn < 0.5
                    letter: tile.current
                    upper: true

                    transform: Matrix4x4 {
                        matrix: root.hinge(-tile.degrees, root.tileHeight / 2)
                    }

                    // Turned away from the light above, it darkens.
                    Rectangle {
                        anchors.fill: parent
                        color: "black"
                        opacity: tile.turn * 2 * 0.7
                    }
                }

                // And its back, past edge-on: the bottom of the new letter,
                // coming down onto the half below and bouncing once there.
                Half {
                    board: root
                    y: root.tileHeight / 2
                    visible: (tile.flipping && tile.turn >= 0.5) || tile.bounce > 0
                    letter: tile.coming
                    upper: false

                    transform: Matrix4x4 {
                        matrix: root.hinge(180 - tile.degrees + tile.bounce * 14, 0)
                    }

                    // Coming back into the light as it lands.
                    Rectangle {
                        anchors.fill: parent
                        color: "black"
                        opacity: Math.max(0, (1 - tile.turn) * 2) * 0.6 + tile.bounce * 0.15
                    }
                }

                // A faint sheen along the top edge of the tile, where the
                // light catches it.
                Rectangle {
                    x: root.corner
                    width: root.tileWidth - root.corner * 2
                    height: Math.max(1, root.tileHeight * 0.015)
                    color: Qt.rgba(1, 1, 1, 0.08)
                }
            }
        }
    }
}
