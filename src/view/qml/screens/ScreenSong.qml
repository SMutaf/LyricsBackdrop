import QtQuick

import "screens.js" as Screens
import "../card_specs.js" as Specs

// What every full-screen screen reads: the song as lines and silences, how far
// into the one that is on it is, what the music is doing, the time of day and
// the cover's colours.
//
// Where the song is moves with every frame while it plays, and everything a
// screen draws follows from that one number, so a line comes in the same way
// whether the song ran up to it, was moved to it or was paused on it.
Item {
    id: root

    required property var lyrics

    // Whether anybody can see it. Nothing moves while nobody can.
    property bool running: true

    // How much later than the player says the lines belong, as the user set it.
    property real offsetMs: 0

    // A time of day to show instead of the clock's, for a picture that has to
    // come out the same twice: { h, m, s }.
    property var pinnedTime: null

    // Whether it is for a picture, where only what is there at one moment is seen.
    property bool posed: false

    // The stage: 1080 units high or more, and 1920 wide or more, whatever the
    // screen. And how many of the screen's pixels one of them is.
    property real wide: 1920
    property real high: 1080
    property real pixel: 1

    // How long before its moment a line starts to come in, so that it can be
    // read when it is sung. The words on the wallpaper have the same.
    property real lead: 0.1

    // --- the song -----------------------------------------------------------

    readonly property string title: root.lyrics.trackTitle
    readonly property string artist: root.lyrics.trackArtist
    readonly property bool playing: root.lyrics.playing

    property var turns: [Screens.nothing]
    property var lines: []
    property bool turkish: false

    function capitals(text) { return Specs.capitals(text, root.turkish); }

    // The song's name, or the time where there is no song.
    readonly property string restText: root.title !== "" ? root.title
                                                          : Screens.two(root.hour) + ":" + Screens.two(root.minute)

    function gather() {
        const texts = root.lyrics.hasSyncedLyrics ? root.lyrics.lines : [];
        const times = root.lyrics.hasSyncedLyrics ? root.lyrics.lineTimes : [];
        const list = [];
        for (let i = 0; i < times.length; ++i) {
            list.push(Number(times[i]));
        }
        // The first letter of a script these faces do not have makes the system
        // look out the fonts that do, which takes it up to a second. Asked for
        // as the song comes on, not in the middle of it.
        const others = texts.join("").match(/[^\u0000-\u024f\u2000-\u206f]/g);
        if (others !== null) {
            letters.advanceWidth(others.slice(0, 40).join(""));
        }
        const made = Screens.turnsOf(texts, list, "", root.byLine ? [] : root.lyrics.lineWords);
        const was = root.rest;
        root.turkish = Specs.isTurkish(root.title + " " + root.artist + " " + texts.join(" "));
        root.k = -1;
        root.l = -1;
        root.lines = made.lines;
        root.turns = made.turns;
        root.step(0);
        root.fresh();
        // The clock goes to its new place rather than being there at once.
        root.restOff = was - root.restNow();
        root.step(0);
    }

    // Whether the user would rather have the screen go by the line, whatever is known.
    readonly property bool byLine: root.options.words === false
    onByLineChanged: root.gather()

    FontMetrics {
        id: letters
        font.family: "Oswald"
    }

    Component.onCompleted: { root.colour(); root.told(); root.gather(); }

    Connections {
        target: root.lyrics
        function onLinesChanged() { root.gather(); }
        function onTrackChanged() { root.gather(); }
        function onPositionTold() { root.told(); }
        function onPlaybackChanged() { root.told(); }
    }

    // --- where it is ----------------------------------------------------------

    // Seconds into the song. A player says where it is now and then and a little
    // off each time; the difference is worn away rather than jumped, so that a
    // line that has come in does not go back out for a moment.
    property real t: 0
    property real off: 0

    // Which turn and which line is on, and how long each has been.
    property int k: -1
    property int l: -1
    property real age: 9
    property real lineAge: 9
    // The same for the turn however long it goes on, for the words in it; and how
    // long the turn has been seen for, where the song did not simply run into it but was
    // moved to it, or its words were just found. That is not the song's time: moved about
    // within a line, the line stays.
    property real into: 9
    property real newly: 9

    // Which turns the two halves of a screen hold: the one that is on and, until
    // everything has settled, the one before it. After that the next one, so
    // that its letters are made while nothing moves and it comes in without a
    // hitch. The same for screens that go by lines alone.
    property int evenTurn: 0
    property int oddTurn: -1
    property int evenLine: -1
    property int oddLine: -1
    // The first of the lines a column of them has to hold.
    property int firstLine: -2

    readonly property real settledAfter: 0.8

    function deal() {
        const other = root.age > root.settledAfter ? root.k + 1 : root.k - 1;
        const even = root.k % 2 === 0;
        root.evenTurn = even ? root.k : other;
        root.oddTurn = even ? other : root.k;

        const quiet = root.lineAge > root.settledAfter;
        const next = quiet ? root.l + 1 : root.l - 1;
        const evenLine = Math.abs(root.l % 2) === 0;
        root.evenLine = evenLine ? root.l : next;
        root.oddLine = evenLine ? next : root.l;
        root.firstLine = quiet ? root.l - 1 : root.l - 2;
    }

    readonly property var now: root.k >= 0 && root.k < root.turns.length ? root.turns[root.k] : Screens.nothing

    // How much the clock has the screen: nothing while a line is on.
    property real rest: 1
    property real restOff: 0

    // How long it has stood paused, so that a line caught halfway in still
    // comes in.
    property real held: 0

    function placeNow() { return (root.lyrics.positionNowMs() - root.offsetMs) / 1000; }

    function told() {
        const gap = root.t - root.placeNow();
        root.off = Math.abs(gap) < 1.5 ? gap : 0;
        root.step(0);
    }

    // How long ago the word that comes `s` seconds into the turn that is on came, or how
    // long until it does, below nothing. The `i` is its place, for words that are all there
    // already as the song is moved into the middle of a line: those come in again. In a
    // picture every word is there.
    function sung(s, i) {
        if (root.posed) {
            return 9;
        }
        const ago = root.into - s;
        return ago < 0 ? ago : Math.min(ago + root.held, root.newly - Math.min(0.03 * i, 0.3));
    }

    function fresh() {
        root.newly = root.playing ? 0 : 9;
    }

    function restNow() {
        const n = root.now;
        return n.rest ? Screens.inOut((root.t - n.t) / 0.9) * (1 - Screens.inOut((root.t - n.end + 0.75) / 0.7)) : 0;
    }

    function step(seconds) {
        root.off = Math.abs(root.off) < 0.0005 ? 0 : root.off * Math.exp(-seconds / 0.2);
        root.t = root.placeNow() + root.off;
        root.held = root.playing ? root.held : Math.min(1.5, root.held + seconds);
        root.newly = Math.min(9, root.newly + seconds);

        // A little back is the player putting itself right, not the line before.
        const at = root.t + root.lead;
        let k = Screens.lastAt(root.turns, at, root.k);
        if (k === root.k - 1 && root.k < root.turns.length && at > root.turns[root.k].t - 0.5) {
            k = root.k;
        }
        if (k !== root.k) {
            const jumped = k !== root.k + 1;
            root.held = 0;
            root.k = k;
            if (jumped) {
                root.fresh();
            }
        }
        let l = root.now.l;
        if (l !== root.l) {
            root.l = l;
        }

        root.into = at - root.now.t;
        root.age = Math.max(0, Math.min(9, at + root.held - root.now.t, root.newly));
        root.lineAge = l >= 0 && l < root.lines.length ? Math.max(0, Math.min(9, at + root.held - root.lines[l].t, root.newly)) : 9;

        root.deal();

        root.restOff = Math.abs(root.restOff) < 0.002 ? 0 : root.restOff * Math.exp(-seconds / 0.22);
        root.rest = Screens.clamp(root.restNow() + root.restOff);
    }

    // --- the music --------------------------------------------------------------

    // The kick drum, and the spectrum in as many bands as the listening gives.
    property real kick: 0
    property var bands: []
    // Goes up whenever the bands have moved, for whoever reads them.
    property int stir: 0
    property bool still: true

    // How loud it is at u, from the lowest at nothing to the highest at one.
    function bar(u) {
        const n = root.bands.length;
        if (root.stir < 0 || n === 0) {
            return 0;
        }
        const at = Screens.clamp(u) * (n - 1), i = Math.floor(at);
        return Screens.mix(root.bands[i], root.bands[Math.min(n - 1, i + 1)], at - i);
    }

    function listen(seconds) {
        const rhythm = root.lyrics.rhythm;
        const heard = root.playing && rhythm !== null && rhythm.active;
        const fall = Math.exp(-seconds / 0.13);
        const hit = heard ? Math.min(1, Math.max(rhythm.kick, rhythm.beatStrength * 0.6)) : 0;
        root.kick = Math.max(hit, root.kick * fall < 0.004 ? 0 : root.kick * fall);

        const bins = heard ? rhythm.bins : [], had = root.bands, next = [];
        const count = Math.max(bins.length, had.length), rise = 1 - Math.exp(-seconds / 0.03);
        let most = root.kick;
        for (let i = 0; i < count; ++i) {
            const was = had[i] || 0, is = i < bins.length ? Math.min(1, bins[i]) : 0;
            const v = is > was ? Screens.mix(was, is, rise) : Math.max(is, was * fall);
            next.push(v < 0.003 ? 0 : v);
            most = Math.max(most, v);
        }
        if (most > 0.003 || !root.still) {
            root.bands = next;
            ++root.stir;
        }
        root.still = most <= 0.003;
    }

    // With every frame the screen shows, and only while there is something to
    // move: a song playing, or what it stirred up settling.
    FrameAnimation {
        running: root.running && (root.playing || !root.still || root.off !== 0 || root.restOff !== 0 || root.held < 1.5)
        onTriggered: root.advance(Math.max(0, Math.min(0.25, frameTime)))
    }

    function advance(seconds) {
        root.listen(seconds);
        root.step(seconds);
        if (root.playing) {
            root.tick();
        }
    }

    // --- the time of day ----------------------------------------------------------

    property int hour: 0
    property int minute: 0
    property real second: 0
    property date today: new Date()

    // In twelve hours where that is how this desktop writes the time.
    readonly property bool twelve: /a|A/.test(Qt.locale().timeFormat(Locale.ShortFormat).replace(/'[^']*'/g, ""))
    readonly property string hourText: Screens.two(root.twelve ? (root.hour + 11) % 12 + 1 : root.hour)
    readonly property string minuteText: Screens.two(root.minute)
    readonly property bool night: Screens.isNight(root.hour)

    function tick() {
        if (root.pinnedTime) {
            root.hour = root.pinnedTime.h;
            root.minute = root.pinnedTime.m;
            root.second = root.pinnedTime.s || 0;
            return;
        }
        const d = new Date();
        root.second = d.getSeconds() + d.getMilliseconds() / 1000;
        if (d.getMinutes() !== root.minute || d.getHours() !== root.hour) {
            root.hour = d.getHours();
            root.minute = d.getMinutes();
            root.today = d;
        }
    }

    Timer {
        // On the second, whatever the last one was late by.
        interval: 1005 - (root.second % 1) * 1000
        running: root.running
        repeat: true
        triggeredOnStart: true
        onTriggered: root.tick()
    }

    // --- the cover ------------------------------------------------------------------

    property url sampleArt
    property var samplePalette: []
    readonly property bool sampled: root.lyrics.artworkUrl.toString() === "" && root.sampleArt.toString() !== ""

    readonly property url art: root.sampled ? root.sampleArt : root.lyrics.artworkUrl
    property var tones: Screens.tonesOf([], null)

    function colour() {
        root.tones = root.sampled ? Screens.tonesOf(root.samplePalette.map(c => Qt.color(c)), null)
                                  : Screens.tonesOf(root.lyrics.artworkPalette, root.lyrics.accentColor);
    }
    onSampledChanged: root.colour()
    onSamplePaletteChanged: root.colour()

    Connections {
        target: root.lyrics
        function onArtworkChanged() { root.colour(); }
        function onAccentColorChanged() { root.colour(); }
    }

    // --- what it is drawn in, with what the user has chosen about it ------------------

    property var options: ({})

    // --- the type -----------------------------------------------------------------------

    readonly property string plainFace: Specs.face
}
