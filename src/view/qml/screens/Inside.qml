import QtQuick

import "screens.js" as Screens
import "holes.js" as Holes

// The next line is there already, inside a letter of this one, and the one after that
// inside a letter of the next. To change the line the screen falls into the letter;
// where nobody sings it falls so slowly that it is there when they begin again.
//
// Each line is a sheet as large as the stage. A sheet lies in the hole of a letter of
// the one before it, so where one of them is says where all of them are.
Item {
    id: root

    required property var s

    readonly property var palettes: [["#f3ede2", "#1b1d2a"], ["#ff6b57", "#fff6ea"], ["#17324d", "#ffd98a"], ["#ffd15c", "#30204f"],
                                     ["#234d3f", "#f7d9e0"], ["#f7c6cf", "#6a1836"], ["#2a2d6e", "#a9e6df"], ["#e9e4f6", "#c0392b"]]

    FontMetrics {
        id: rule
        font.family: "Archivo Black"
        font.pixelSize: 200
    }

    // The lines, with the name of the song before the first and after the last. The
    // silences between are only the time one takes to go into another.
    readonly property var sheets: root.s.turns.filter((turn, i) => !turn.rest || i === 0 || i === root.s.turns.length - 1)

    // When the one after sheet i begins to be fallen into, and when it is there.
    function leaves(i) {
        const next = root.sheets[i + 1].t, end = root.sheets[i].end;
        return i > 0 && end < next - 0.8 ? end - 0.1 : next - 0.62;
    }
    function lands(i) { return root.sheets[i].t + 0.08; }

    // Which sheet the screen is on or falling out of, and how far it has fallen.
    readonly property int c: Math.max(0, Screens.lastAt(root.sheets, root.s.t - 0.08, root.s.l + 1))
    readonly property real fallen: {
        if (root.c + 1 >= root.sheets.length) {
            return 0;
        }
        const from = root.leaves(root.c), long_ = root.lands(root.c + 1) - from, u = Screens.clamp((root.s.t - from) / long_);
        return long_ > 1.5 ? Screens.mix(u, Screens.inOut(u), 0.7) : Screens.inOut(u);
    }

    // It never stands quite still: a little nearer all the time, and a little to and fro.
    readonly property real since: Math.max(0, root.s.t - (root.c > 0 && root.c < root.sheets.length ? root.lands(root.c) : 0))
    readonly property real near: 0.026 * (1 - Math.exp(-root.since / 5)) * (1 - root.fallen)
    readonly property real loose: (1 - Math.exp(-root.since / 2)) * (1 - root.fallen)

    // Where the sheets are, from the one the screen is on inwards: how large each is
    // and where its corner is.
    readonly property var places: {
        const list = [];
        let k = 1, x = 0, y = 0;
        for (let i = root.c; i < root.c + 4; ++i) {
            const slot = slots.itemAt(i % 4), gate = slot !== null && slot.n === i ? slot.gate : null;
            if (i === root.c && gate !== null) {
                // Towards the one point that is in the same place on both sheets.
                const size = Math.pow(gate.k, -(root.fallen + root.near)), to = 1 - gate.k;
                x = gate.x / to * (1 - size) + 18 * root.loose * Math.sin(root.s.t * 0.62);
                y = gate.y / to * (1 - size) + 13 * root.loose * Math.cos(root.s.t * 0.47);
                k = size;
            }
            list.push({ k: k, x: x, y: y });
            if (gate === null) {
                break;
            }
            x += gate.x * k;
            y += gate.y * k;
            k *= gate.k;
        }
        return list;
    }

    // Until the fall has settled the fourth sheet is the one just left, and after that
    // one that is made ready long before it can be seen.
    readonly property int first: root.since > 0.8 ? root.c : root.c - 1

    Rectangle {
        anchors.fill: parent
        color: root.palettes[root.c % 8][0]
    }

    Repeater {
        id: slots

        model: 4

        delegate: Item {
            id: sheet

            objectName: "insideSheet"

            required property int index

            readonly property int n: root.first + ((sheet.index - root.first) % 4 + 4) % 4
            readonly property var it: sheet.n >= 0 && sheet.n < root.sheets.length ? root.sheets[sheet.n] : null
            readonly property string text: sheet.it === null ? "" : sheet.it.rest ? root.s.restText : sheet.it.text
            readonly property var words: sheet.it === null ? ({ timed: false, list: [] }) : Screens.wordsOf(sheet.it, sheet.text)
            readonly property var palette: root.palettes[Math.max(0, sheet.n) % 8]

            readonly property var block: sheet.text === "" || rule.font.pixelSize !== 200 || root.width < 200
                ? ({ size: 200, rows: [] })
                : Screens.blockOf(rule, sheet.words.list, { size: 264, width: root.width - 340, high: root.height - 230, most: 4, lead: 0.98 })
            readonly property var written: sheet.block.rows.length === 0 ? [] : Screens.placesOf(rule, sheet.words.list, sheet.block)

            // The hole the next sheet lies in: the largest there is, and rather one
            // near the middle. A line without any gets a dot under it.
            readonly property var gate: {
                if (sheet.block.rows.length === 0 || sheet.n + 1 >= root.sheets.length) {
                    return null;
                }
                const size = sheet.block.size, narrow = Math.min(1 / root.width, 0.5625 / root.height) * 0.96;
                let best = null, most = 0;
                sheet.written.forEach(function (word, w) {
                    const letters = Array.from(word.text);
                    letters.forEach(function (letter, i) {
                        const hole = Holes.of(letter);
                        if (hole === null) {
                            return;
                        }
                        const from = rule.advanceWidth(letters.slice(0, i + 1).join("")) - rule.advanceWidth(letter);
                        const x = root.width / 2 + word.x + from * size / 200, y = root.height / 2 + word.y;
                        const cx = x + hole.cx * size, cy = y + hole.cy * size, k = hole.wide * size * narrow;
                        const good = k / (1 + Math.hypot(cx - root.width / 2, cy - root.height / 2) / 1400);
                        if (good > most) {
                            most = good;
                            best = { word: w, k: k, x: cx - k * root.width / 2, y: cy - k * root.height / 2,
                                     box: Qt.rect(x + hole.x * size, y + hole.y * size, hole.w * size, hole.h * size), round: hole.round };
                        }
                    });
                });
                if (best === null) {
                    const y = root.height - 74;
                    best = { word: -1, k: 0.02, x: root.width * 0.49, y: y - root.height * 0.01,
                             box: Qt.rect(root.width / 2 - 34, y - 34, 68, 68), round: 0.5 };
                }
                return best;
            }

            readonly property var place: root.places[sheet.n - root.c] || null

            width: root.width
            height: root.height
            visible: sheet.place !== null && sheet.text !== ""
            z: sheet.n
            transform: [
                Scale { xScale: sheet.place !== null ? sheet.place.k : 1; yScale: xScale },
                Translate { x: sheet.place !== null ? sheet.place.x : 0; y: sheet.place !== null ? sheet.place.y : 0 }
            ]

            // The ground of the next sheet, behind the letter it is seen through.
            Rectangle {
                visible: sheet.gate !== null
                x: sheet.gate !== null ? sheet.gate.box.x : 0
                y: sheet.gate !== null ? sheet.gate.box.y : 0
                width: sheet.gate !== null ? sheet.gate.box.width : 0
                height: sheet.gate !== null ? sheet.gate.box.height : 0
                radius: sheet.gate !== null ? sheet.gate.round * Math.min(width, height) : 0
                color: root.palettes[(Math.max(0, sheet.n) + 1) % 8][0]
            }

            Repeater {
                model: sheet.written.length

                delegate: Item {
                    id: word

                    required property int index
                    readonly property var at: sheet.written[word.index] || null
                    // How long ago it was sung, where that is known: until then it is
                    // only just there. Not see-through, or what lies behind the letter
                    // would show.
                    readonly property real ago: !sheet.words.timed || word.at === null || sheet.n < root.c ? 9
                        : Math.min(9, root.s.t + root.s.lead - sheet.it.t - word.at.s)
                    // The one that is looked through has to keep its place.
                    readonly property real pop: word.ago <= 0 || word.ago > 1 || (sheet.gate !== null && sheet.gate.word === word.index)
                        ? 1 : 1 + 0.13 * Math.exp(-7 * word.ago) * Math.cos(word.ago * 16)

                    x: root.width / 2 + (word.at !== null ? word.at.x + word.at.w / 2 : 0)
                    y: root.height / 2 + (word.at !== null ? word.at.y : 0) - sheet.block.size * 0.35
                    scale: word.pop

                    Text {
                        x: word.at !== null ? -word.at.w / 2 : 0
                        y: sheet.block.size * 0.35 - baselineOffset * sheet.block.size / 200
                        text: word.at !== null ? word.at.text : ""
                        color: word.ago >= 0.1 ? sheet.palette[1]
                            : Screens.between(sheet.palette[0], sheet.palette[1], Screens.mix(0.2, 1, Screens.clamp(word.ago / 0.1)))
                        font: rule.font
                        renderType: Text.CurveRendering
                        transform: Scale { xScale: sheet.block.size / 200; yScale: xScale }
                    }
                }
            }
        }
    }
}
