import QtQuick

// The music as a row of bars for a card, low notes on the left and high on
// the right: each bar answers to its own stretch of the spectrum, jumps up
// with it at once and sinks back a fifth of the way at each new reading --
// the way the cyber and terminal cards' bars move, so that every bar has a
// life of its own instead of a whole row rising and falling as one.
//
// The higher bars are lifted a little, since the top of a song is quieter
// than its bottom and would otherwise hardly move.
QtObject {
    id: bands

    property var rhythm: null
    property bool on: false

    // How many bars.
    property int count: 8

    // Above one, the bars crowd towards the low end, where most of what is
    // heard in a song happens.
    property real lean: 1.3

    // One level for each bar, from nought to one.
    property var levels: []

    readonly property bool hearing: bands.on && bands.rhythm !== null && bands.rhythm.active

    function at(index) {
        return index < bands.levels.length ? bands.levels[index] : 0;
    }

    // What one bar hears now, from the spectrum where there is one and from
    // the three broad bands where there is not.
    function heard(index) {
        const bins = bands.rhythm.bins;
        const where = Math.pow((index + 0.5) / bands.count, bands.lean);
        let level = 0;

        if (bins !== undefined && bins.length > 0) {
            const n = bins.length;
            if (bands.count >= n) {
                // More bars than bands: each bar between its two nearest.
                const at = Math.max(0, Math.min(n - 1, where * n - 0.5));
                const low = Math.floor(at);
                const high = Math.min(n - 1, low + 1);
                level = bins[low] + (bins[high] - bins[low]) * (at - low);
            } else {
                // Fewer: each bar the loudest of its own stretch.
                const from = Math.floor(Math.pow(index / bands.count, bands.lean) * n);
                const to = Math.max(from + 1, Math.floor(Math.pow((index + 1) / bands.count, bands.lean) * n));
                for (let b = from; b < Math.min(to, n); ++b) {
                    level = Math.max(level, bins[b]);
                }
            }
        } else {
            level = where < 0.34 ? bands.rhythm.bass : where < 0.67 ? bands.rhythm.mid : bands.rhythm.treble;
        }

        return Math.min(1, (Number(level) || 0) * (1 + 0.7 * where));
    }

    property Connections listen: Connections {
        target: bands.rhythm
        enabled: bands.hearing

        function onChanged() {
            const out = [];
            for (let i = 0; i < bands.count; ++i) {
                const now = bands.heard(i);
                const was = bands.at(i);
                out.push(now > was ? now : was + (now - was) * 0.2);
            }
            bands.levels = out;
        }
    }

    onHearingChanged: if (!bands.hearing) bands.levels = []
}
