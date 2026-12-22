import QtQuick

import "card_specs.js" as Specs

// What most cards are drawn on: a plate measured in units of its own, so
// that a card is laid out once, in whole numbers, and drawn at any size.
// How many units across it is comes from the card's entry in card_specs.js.
Item {
    id: plate

    property Item card
    property string look: ""

    readonly property real w: plate.width
    readonly property real h: plate.height
    readonly property var sheet: Specs.style(plate.look).sheet !== undefined
                                 ? Specs.style(plate.look).sheet : [600, 600]
    readonly property real u: plate.w / plate.sheet[0]

    // A place on the plate, and a size, which is never nothing.
    function at(n) {
        return Math.round(n * plate.u);
    }
    function px(n) {
        return Math.max(1, Math.round(n * plate.u));
    }
    // A size of type.
    function pt(n) {
        return Math.max(6, Math.round(n * plate.u));
    }

    readonly property string title: plate.card !== null ? plate.card.title : ""
    readonly property string artist: plate.card !== null ? plate.card.artist : ""
    readonly property url art: plate.card !== null ? plate.card.artwork : ""
    readonly property color base: plate.card !== null ? plate.card.base : "#8a5a7c"
    readonly property var tones: plate.card !== null ? plate.card.tones : []
    readonly property bool playing: plate.card !== null && plate.card.spinning
    readonly property real progress: plate.card !== null ? Math.max(0, Math.min(1, plate.card.progress)) : 0.4
    readonly property real fine: plate.card !== null ? plate.card.sharpScale : 1

    // The song and its singer, as one line says them.
    readonly property string both: plate.artist === "" ? plate.title
                                   : plate.title === "" ? plate.artist : plate.title + ", " + plate.artist

    function capitals(text) {
        return Specs.capitals(text, plate.card !== null && plate.card.turkish);
    }

    // The cover's colour as a printer's ink or a lamp has it: at least so
    // rich, and as light as said. A grey cover gives the one in its place.
    function inked(rich, light, otherwise) {
        return plate.base.hslHue < 0 || plate.base.hslSaturation < 0.1
               ? Qt.color(otherwise)
               : Qt.hsla(plate.base.hslHue, Math.max(rich, Math.min(0.92, plate.base.hslSaturation)), light, 1);
    }

    // A colour as heavy as said: its hue, at least so rich, and as light as
    // gives it this much light to the eye. Two colours weighed so stand out
    // from each other alike whatever hues they are.
    function weighed(from, rich, light) {
        const grey = from.hslHue < 0 || from.hslSaturation < 0.06;
        const hue = grey ? 0 : from.hslHue;
        const full = grey ? 0 : Math.max(rich, Math.min(0.95, from.hslSaturation));
        let low = 0;
        let high = 1;
        for (let i = 0; i < 14; ++i) {
            const at = (low + high) / 2;
            const c = Qt.hsla(hue, full, at, 1);
            const seen = 0.2126 * Math.pow(c.r, 2.2) + 0.7152 * Math.pow(c.g, 2.2) + 0.0722 * Math.pow(c.b, 2.2);
            if (seen < light) {
                low = at;
            } else {
                high = at;
            }
        }
        return Qt.hsla(hue, full, low, 1);
    }
    function mixed(a, b) {
        return Qt.rgba((a.r + b.r) / 2, (a.g + b.g) / 2, (a.b + b.b) / 2, 1);
    }

    // The time, for a card that says it.
    property bool telling: false
    property date now: new Date()

    Timer {
        interval: 15000
        running: plate.telling
        repeat: true
        onTriggered: plate.now = new Date()
    }

    // How long the song has been on, for a card that says that, how long it is
    // and how long is left.
    property bool counting: false
    readonly property string clock: ticker.now
    readonly property string songLength: ticker.length
    readonly property string songLeft: ticker.left

    function timed(between) {
        return ticker.both(between);
    }

    CardClock {
        id: ticker
        card: plate.card
        on: plate.counting
    }
}
