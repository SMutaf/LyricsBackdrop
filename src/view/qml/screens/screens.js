.pragma library
.import "../lyricstyles/singing.js" as Singing

// What the full-screen screens share: easing, setting a line in rows, the order
// of the song's lines and silences, and colours from a cover.
//
// Often only the moment a line begins is known. When a word is sung is asked by the
// screens that can show it and only where the lyrics say so, and is never guessed.

// Every screen there is, in the order they are offered and the arrow keys go
// through them: the ones that are only the line first, then the loud ones, then the
// ones with the time, and in each the ones that catch the eye before the quiet ones. The shaded ones are drawn by the graphics card and cannot be
// drawn without one.
//
// All of them go by the word where that is known, each in its own way, and by the line for
// whoever would rather have that on one of them.
//
// The colours of a screen that can be chosen are in its list of them:
//   own    what it is until one is chosen: a colour, the album's, or worked out from
//          the others        album  which of the cover's colours it is when asked for
//   on     what it has to be read on, another of them or a colour
//   when   whether it is there only in the white look of the screen, or in the black
//   looks  the looks it is there in, where it is not in all of them
// One without a name is not offered. Like the ones marked so, it follows from others.
//
// Swap is whether the two change places with every line, where they can. And looks are
// the ways it can be drawn, the one it comes with first.
//
// Where a screen is made of more colours than anybody wants to match, they are chosen all
// at once: it has sets of them, the one it comes with first, which says nothing about them.
// Strips are the ones a set is told by before it is chosen.

// How a screen with the cover on it shows it. A cover may be a small picture, and in
// none of these does it have to fill the screen.
var coverLooks = [{ id: "cover" }, { id: "record", shaded: true }, { id: "dots", shaded: true },
                  { id: "colours", shaded: true }];

// A set for the kaleidoscope, from the darkest up: petals as much as pieces of glass or paints.
function sixOf(ground, first, second, third, fourth, fifth) {
    return { throat: ground, fold: first, petals: second, rim: third, pollen: fourth, behind: fifth,
             background: ground, first: first, second: second, third: third, fourth: fourth, fifth: fifth };
}

var all = [
    { id: "belt", name: "Belt", kind: "line", looks: coverLooks, colours: [
        { id: "lyrics", name: "Lyrics", own: "album", album: "deep", on: "band" },
        { id: "band", name: "Band", own: "#fbfbf9", album: "light" },
        { id: "stripes", name: "Stripes", own: "album", album: "hot", on: "band", least: 1.6 },
        { id: "background", name: "Background", own: "album", album: "soft", looks: ["cover", "record", "dots"] },
        { id: "paper", own: function (o) { return own(o, "background") ? paperOn(o.made.background) : o.tones.light; } },
        { id: "title", own: function (o) { return own(o, "lyrics") ? o.made.lyrics : o.tones.mid; }, on: "band" },
        { id: "shade", own: function (o) { return own(o, "background") ? shadowOn(o.made.background) : o.tones.deep; } }] },
    { id: "shadow", name: "Shadow", kind: "line", shaded: true },
    { id: "statue", name: "Statue", kind: "line", shaded: true,
      looks: [{ id: "sway" }, { id: "turn" }, { id: "still" }],
      strips: ["background", "statue", "lyrics"], sets: [
        { id: "ink", name: "Ink" },
        { id: "night", name: "Night", colours: { background: "#0b0b0e", statue: "#e6e2da", lyrics: "#f6f2ea", over: "#101014" } },
        // As they were painted on vases.
        { id: "vase", name: "Vase", colours: { background: "#d8703a", statue: "#17100d", lyrics: "#17100d", over: "#ffe6cf" } },
        { id: "aegean", name: "Aegean", colours: { background: "#1f55b0", statue: "#f2efe6", lyrics: "#ffffff", over: "#123a80" } },
        { id: "bronze", name: "Bronze", colours: { background: "#efe6d2", statue: "#17493f", lyrics: "#17493f", over: "#fbf3df" } }],
      colours: [
        { id: "lyrics", name: "Lyrics", own: "#0b0b0b", album: "deep", on: "background" },
        { id: "over", name: "Lyrics on the statue", own: "#ffffff", album: "pale", on: "statue" },
        { id: "statue", name: "Statue", own: "#000000", album: "mid" },
        { id: "background", name: "Background", own: "#ffffff", album: "light" }] },
    { id: "kaleidoscope", name: "Kaleidoscope", kind: "line", shaded: true,
      looks: [{ id: "petals" }, { id: "glass" }, { id: "cover" }, { id: "marbling" }],
      strips: { petals: ["fold", "petals", "rim", "pollen", "behind"], glass: ["background", "first", "second", "third", "fourth"],
                marbling: ["background", "first", "second", "third", "fourth"] }, sets: [
        { id: "garden", name: "Garden" },
        { id: "plum", name: "Plum", colours: sixOf("#180a24", "#7a1f6e", "#f2557f", "#ffd9c7", "#38c6d9", "#4a2bb0") },
        { id: "autumn", name: "Autumn", colours: sixOf("#1d0f08", "#8c2f12", "#e9782a", "#ffe7bd", "#2f8f7f", "#c4a23a") },
        { id: "lagoon", name: "Lagoon", colours: sixOf("#04141f", "#0b4f78", "#19a7b8", "#dcf7ee", "#ff7a5c", "#1f6f5c") },
        { id: "silver", name: "Silver", colours: sixOf("#0e0f12", "#565b66", "#b9bfca", "#ffffff", "#e3262e", "#7d8594") }],
      colours: [
        { id: "lyrics", name: "Lyrics", own: "#ffffff", album: "pale", on: "#303030" },
        { id: "petals", name: "Flowers", own: "#5f86ff", album: "hot" },
        { id: "pollen", name: "Pollen", own: "#ffae2b", album: "light" },
        { id: "behind", name: "Flowers behind", own: "#8d1f55", album: "mid" },
        // From the rim of a petal down into the flower.
        { id: "rim", own: function (o) { return o.kept.petals ? petalAt(o.made.petals, 0, 0.945) : "#e4ecff"; } },
        { id: "fold", own: function (o) { return o.kept.petals ? petalAt(o.made.petals, 0.058, 0.4) : "#3527a8"; } },
        { id: "throat", own: function (o) { return o.kept.petals ? petalAt(o.made.petals, 0.085, 0.13) : "#16093a"; } },
        // Pieces of glass, or paints.
        { id: "first", name: "First colour", own: inGlass("#e0203c", "#c8322b"), album: "hot" },
        { id: "second", name: "Second colour", own: inGlass("#1273e6", "#1f7f8c"), album: "mid" },
        { id: "third", name: "Third colour", own: inGlass("#ffc02e", "#f6ead2"), album: "light" },
        { id: "fourth", name: "Fourth colour", own: inGlass("#0fae86", "#e6a72e"), album: "soft" },
        { id: "fifth", own: function (o) {
            return o.kept.first || o.kept.second ? between(o.made.first, o.made.second, 0.5) : o.made.look === "glass" ? "#8a3fe0" : "#3b63b8";
        } },
        { id: "background", name: "Background", own: inGlass("#0c0a12", "#10264a"), album: "deep" }] },
    { id: "fish", name: "Fish", kind: "line", shaded: true,
      looks: [{ id: "leaves" }, { id: "paper" }, { id: "threads" }],
      strips: ["light", "second", "body", "fins", "tips"], sets: [
        { id: "ember", name: "Ember" },
        { id: "dusk", name: "Dusk", colours: { body: "#5b46e8", fins: "#c8327a", tips: "#ffb0c8", light: "#1238d8", second: "#7a18e0" } },
        { id: "koi", name: "Koi", colours: { body: "#f0ece4", fins: "#e23a22", tips: "#ffe9dc", light: "#0c8a5a", second: "#12a8c8" } },
        { id: "gold", name: "Gold", colours: { body: "#1d2230", fins: "#b3121c", tips: "#e8b04a", light: "#c98a10", second: "#8a1c10" } },
        { id: "reef", name: "Reef", colours: { body: "#12b8b0", fins: "#ff6a5c", tips: "#ffe08a", light: "#0a5a9a", second: "#e0287a" } }],
      colours: [
        { id: "lyrics", name: "Lyrics", own: "#ffffff", album: "pale", on: "#2a1210" },
        { id: "body", name: "Fish", own: "#2a5cf0", album: "mid" },
        { id: "fins", name: "Fins", own: "#e8541c", album: "hot" },
        { id: "tips", name: "Fin tips", own: "#ffb52e", album: "light" },
        // The lamps it swims between.
        { id: "light", name: "Light", own: "#d8200a", album: "hot" },
        { id: "second", name: "Second light", own: "#ff7a18", album: "soft" }] },
    { id: "smoke", name: "Smoke", kind: "line", shaded: true,
      strips: ["background", "smoke", "lyrics"], sets: [
        { id: "ember", name: "Ember" },
        { id: "night", name: "Night", colours: { background: "#04060f", smoke: "#2f7bff", lyrics: "#ffffff" } },
        { id: "milk", name: "Milk", colours: { background: "#a3121a", smoke: "#f6efe6", lyrics: "#fff6ec", over: "#8a0c14" } },
        { id: "honey", name: "Honey", colours: { background: "#e8b52a", smoke: "#1d1a2e", lyrics: "#1d1a2e", over: "#ffd257" } },
        { id: "rose", name: "Rose", colours: { background: "#12302c", smoke: "#ff7fa8", lyrics: "#fffaf5" } }],
      colours: [
        { id: "lyrics", name: "Lyrics", own: "#ffffff", album: "pale", on: "background" },
        { id: "smoke", name: "Smoke", own: "#ff5a14", album: "hot" },
        { id: "background", name: "Background", own: "#060607", album: "deep" },
        // Where the smoke is behind them, words that would be lost in it are in the colour
        // of the background.
        { id: "over", own: function (o) {
            return apart(Qt.color(o.made.lyrics), Qt.color(o.made.smoke)) >= 2.4 ? o.made.lyrics : readable(o.made.background, o.made.smoke, 3);
        } }] },
    { id: "titles", name: "Titles", kind: "line" },
    { id: "inside", name: "Inside", kind: "line" },
    { id: "crowd", name: "Crowd", kind: "line", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#fff3da", album: "pale", on: "cards" },
        { id: "cards", name: "Cards", own: "#14606b", album: "deep" },
        { id: "wave", name: "Wave", own: "#ff8a4c", album: "hot", on: "cards", least: 1.6 }] },
    { id: "eclipse", name: "Eclipse", kind: "line", shaded: true, white: false, colours: [
        { id: "light", name: "Light", own: "#ff9945", album: "hot", on: "#000000", when: false },
        { id: "whiteLight", name: "Light", own: "#000000", album: "mid", on: "#ffffff", when: true }] },
    { id: "pool", name: "Pool", kind: "line", shaded: true },
    { id: "reed", name: "Reed", kind: "line", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#171726", album: "deep", on: "background" },
        { id: "light", name: "Light", own: "#ff7854", album: "hot" },
        { id: "background", name: "Background", own: "#edf0f2", album: "light" }] },
    { id: "bars", name: "Bars", kind: "line", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#19140c", album: "deep", on: "background" },
        { id: "bars", name: "Bars", own: function (o) { return o.made.lyrics; }, album: "mid", on: "background" },
        { id: "background", name: "Background", own: "#e6a71e", album: "hot" }] },
    { id: "gatefold", name: "Gatefold", kind: "line", looks: coverLooks, colours: [
        { id: "lyrics", name: "Lyrics", own: "album", album: "pale", on: "background" },
        { id: "background", name: "Background", own: "album", album: "deep" },
        { id: "page", name: "Cover page", own: "album", album: "soft", looks: ["cover", "record"] },
        { id: "shade", own: function (o) { return own(o, "page") ? shadowOn(o.made.page) : o.tones.deep; } },
        { id: "artist", own: function (o) {
            return own(o, "lyrics") ? between(o.made.lyrics, o.made.background, 0.3) : o.tones.soft;
        }, on: "background" }] },
    { id: "sky", name: "Sky", kind: "line", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#fbfcff", album: "pale", on: "background" },
        { id: "background", name: "Sky", own: "#2666cc", album: "mid" },
        // A sky is lighter towards the ground.
        { id: "low", own: function (o) { return o.kept.background ? skyLow(o.made.background) : "#80bdf0"; } }] },
    { id: "cue", name: "Cue", kind: "line", colours: [
        { id: "lyrics", name: "Lyrics", own: "#171615", album: "deep", on: "cards" },
        { id: "cards", name: "Cards", own: "#fbfcfa", album: "pale" },
        { id: "background", name: "Background", own: "#8db3a4", album: "soft" },
        { id: "title", own: function (o) {
            return own(o, "lyrics") ? o.made.lyrics : o.kept.lyrics ? o.tones.hot : "#c33b2a";
        }, on: "cards" },
        { id: "shade", own: function (o) { return o.kept.background ? shadowOn(o.made.background) : "#1c332b"; } }] },
    { id: "pull", name: "Pull", kind: "line", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#ffb4a2", album: "soft", on: "background" },
        { id: "threads", name: "Threads", follows: true, own: function (o) {
            return o.kept.lyrics || o.kept.background ? between(o.made.background, o.made.lyrics, 0.34) : "#8f3148";
        }, album: "mid" },
        { id: "background", name: "Background", own: "#4a0d2a", album: "deep" }] },
    { id: "label", name: "Label", kind: "line", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#eefaf4", album: "pale", on: "tape" },
        { id: "tape", name: "Label", own: "#0c6b47", album: "mid" },
        { id: "background", name: "Background", own: "#f4d3da", album: "light" },
        { id: "shade", own: function (o) { return o.kept.background ? shadowOn(o.made.background) : "#5e2030"; } }] },
    { id: "arcs", name: "Arcs", kind: "line", shaded: true },
    { id: "stripes", name: "Stripes", kind: "line", shaded: true },
    { id: "spray", name: "Spray", kind: "loud", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#d6000c", album: "hot", on: "background" },
        { id: "background", name: "Background", own: "#f6f6f6", album: "light" }] },
    { id: "blocks", name: "Blocks", kind: "loud", swap: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#ffffff", album: "pale", on: "background" },
        { id: "background", name: "Background", own: "#e2000f", album: "hot" }] },
    { id: "copy", name: "Copy", kind: "loud", shaded: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#e2000f", album: "hot", on: "background" },
        { id: "background", name: "Background", own: "#ffffff", album: "light" }] },
    { id: "chant", name: "Chant", kind: "loud", swap: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#ffffff", album: "pale", on: "background" },
        { id: "background", name: "Background", own: "#e2000f", album: "hot" }] },
    { id: "flap", name: "Flap", kind: "clock", colours: [
        { id: "background", name: "Background", own: "#ee6a26", album: "hot" }] },
    { id: "night", name: "Night", kind: "clock", shaded: true, colours: [
        { id: "lamps", name: "Lamps", own: "#ff3a22", album: "hot", on: "#050101" }] },
    { id: "cover", name: "Cover", kind: "clock", shaded: true },
    { id: "horizon", name: "Horizon", kind: "clock" },
    { id: "halves", name: "Halves", kind: "clock", swap: true, colours: [
        { id: "lyrics", name: "Lyrics", own: "#f6f6f4", album: "pale", on: "background" },
        { id: "background", name: "Background", own: "#0a0a0a", album: "deep" }] },
    { id: "side", name: "Side", kind: "clock", colours: [
        { id: "lyrics", name: "Lyrics", own: "#ffffff", album: "pale", on: "background" },
        { id: "clock", name: "Clock", own: "album", album: "soft", on: "background" },
        { id: "background", name: "Background", own: "#000000", album: "deep" }] },
    { id: "desk", name: "Desk", kind: "clock", shaded: true },
    { id: "ink", name: "Ink", kind: "clock", colours: [
        { id: "lyrics", name: "Lyrics", own: function (o) { return o.night ? "#eeeeee" : "#121212"; },
          album: ["deep", "pale"], on: "background" },
        { id: "clock", name: "Clock", own: function (o) { return o.made.lyrics; }, album: ["mid", "soft"], on: "background" },
        // The page is black at night.
        { id: "background", name: "Background", own: function (o) { return o.night ? "#000000" : "#ffffff"; },
          album: ["light", "deep"] }] }
];

function indexOf(id) {
    for (var i = 0; i < all.length; ++i) {
        if (all[i].id === id) { return i; }
    }
    return 0;
}

// ---- the colours of a screen ----------------------------------------------------

// Something for every name any of them asks by. The screen before is still there for
// a moment as another takes over, and still asks for its own.
var askedFor = (function () {
    var names = { swap: false, white: false, words: true, look: "" };
    all.forEach(function (look) { (look.colours || []).forEach(function (part) { names[part.id] = "#000000"; }); });
    return names;
})();

function isNight(hour) { return hour >= 20 || hour < 7; }

// How bright a colour is to the eye, and how far apart two are: nothing at one,
// black and white at twenty-one.
function brightness(c) {
    var of = function (v) { return v <= 0.03928 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4); };
    return 0.2126 * of(c.r) + 0.7152 * of(c.g) + 0.0722 * of(c.b);
}
function apart(a, b) {
    var x = brightness(a), y = brightness(b);
    return (Math.max(x, y) + 0.05) / (Math.min(x, y) + 0.05);
}

// A colour as it is where it can be read on the other, and otherwise lighter or
// darker until it can. What is nearly black, white or grey goes over to the other end:
// on its way there it would only be a muddy one of a colour nobody saw in it.
function readable(colour, ground, least) {
    var c = Qt.color(colour), on = Qt.color(ground);
    if (apart(c, on) >= least) { return colour; }
    var up = brightness(on) < 0.18, h = Math.max(0, c.hslHue), s = c.hslSaturation, l = c.hslLightness, made = c;
    if (s < 0.2 || l < 0.25 || l > 0.85) { return Qt.hsla(h, Math.min(s, 0.45), up ? 0.94 : 0.12, 1); }
    while (apart(made, on) < least && l >= 0 && l <= 1) {
        l += up ? 0.02 : -0.02;
        made = Qt.hsla(h, s, clamp(l), 1);
    }
    return made;
}

function between(from, to, t) {
    var a = Qt.color(from), b = Qt.color(to);
    return Qt.rgba(mix(a.r, b.r, t), mix(a.g, b.g, t), mix(a.b, b.b, t), 1);
}
// What a shadow on it is made of, and what a sky of it is lower down.
function shadowOn(ground) {
    var c = Qt.color(ground);
    return Qt.hsla(Math.max(0, c.hslHue), c.hslSaturation * 0.8, Math.min(0.22, c.hslLightness * 0.35), 1);
}
// And what a sheet of paper that lies on it is.
function paperOn(ground) {
    var c = Qt.color(ground);
    return Qt.hsla(Math.max(0, c.hslHue), c.hslSaturation * 0.5, 0.92, 1);
}
function skyLow(high) {
    var c = Qt.color(high), l = c.hslLightness, h = c.hslHue < 0 ? 0 : c.hslHue;
    return Qt.hsla(h > 0.5 && h < 0.72 ? h - 0.028 : h, c.hslSaturation, Math.min(0.97, l + 0.245 * clamp(0.4 + 1.26 * l)), 1);
}

// Another part of a petal of that colour: as light as asked, and as much round the
// wheel towards violet, which is the way a flower goes as it gets darker.
function petalAt(colour, round, light) {
    var c = Qt.color(colour), h = Math.max(0, c.hslHue), to = 0.71 - h;
    var way = Math.abs(to) > 0.5 ? -1 : 1;
    return Qt.hsla((h + 1 + way * (to < 0 ? -1 : 1) * Math.min(round, Math.abs(to))) % 1, c.hslSaturation * (round > 0 ? 0.72 : 1), light, 1);
}
// What it is in the glass of the kaleidoscope, and what in its marbling.
function inGlass(glass, marbling) { return function (o) { return o.made.look === "glass" ? glass : marbling; }; }

// Whether a colour is one to choose in the screen as it is drawn now.
function isOffered(part, made) {
    return part.name !== undefined && (part.when === undefined || part.when === made.white)
        && (part.looks === undefined || part.looks.indexOf(made.look) >= 0);
}

// The colours of the set that was chosen, as if each had been picked by itself, or each of
// them the album's.
function keptFor(look, kept) {
    if (look.sets === undefined) { return kept; }
    var made = kept.look === undefined ? {} : { look: kept.look };
    if (kept.colours === "album") {
        look.colours.forEach(function (part) { if (part.name !== undefined) { made[part.id] = "album"; } });
    } else {
        look.sets.forEach(function (set) { if (set.id === kept.colours) { Object.assign(made, set.colours); } });
    }
    return made;
}
// Which set that is, and which of its colours it is told by. In a look that has none of
// them there are no sets to choose from.
function setOf(look, kept) {
    if (look.sets === undefined) { return ""; }
    return kept.colours === "album" || look.sets.some(function (set) { return set.id === kept.colours; }) ? kept.colours : look.sets[0].id;
}
function stripsOf(look, made) {
    return look.sets === undefined ? [] : Array.isArray(look.strips) ? look.strips : look.strips[made.look] || [];
}

// Whether the user has picked a colour for it, and not the album's.
function own(o, id) { return o.kept[id] !== undefined && o.kept[id] !== "album"; }

// What a screen is drawn in, with what the user has chosen about it, which is kept
// by the name of the screen: for each of its colours one of their own, the word
// album for the one the cover has for it, or nothing, and where it has sets of them the
// name of one or the word album. Whether it goes by the word. Grounds come first and what is
// read on them after, so that a colour nobody picked keeps out of the way of one that
// somebody did. And which of its looks: without a graphics card, one that needs none.
function optionsOf(look, chosen, tones, night, plain) {
    var its = chosen && chosen[look.id] ? chosen[look.id] : {};
    var o = { kept: keptFor(look, its), tones: tones, night: night === true, made: {} };
    var parts = look.colours || [], name;
    for (name in askedFor) { o.made[name] = askedFor[name]; }
    o.made.words = its.words !== false;
    ["swap", "white"].forEach(function (flag) {
        if (look[flag] !== undefined) { o.made[flag] = o.kept[flag] !== undefined ? o.kept[flag] === true : look[flag]; }
    });

    if (look.looks !== undefined) {
        o.made.look = look.looks[0].id;
        look.looks.forEach(function (one) {
            if (one.id === o.kept.look && !(plain && one.shaded)) { o.made.look = one.id; }
        });
    }

    parts.forEach(function (part) { if (own(o, part.id)) { o.made[part.id] = o.kept[part.id]; } });
    [true, false].forEach(function (grounds) {
        parts.forEach(function (part) {
            var ground = part.on === undefined && part.name !== undefined && part.follows !== true;
            if (ground === grounds && !own(o, part.id)) { o.made[part.id] = colourOf(part, parts, o); }
        });
    });
    return o.made;
}

function colourOf(part, parts, o) {
    var asked = o.kept[part.id] === "album", least = part.least || 3;
    var c = asked ? "album" : typeof part.own === "function" ? part.own(o) : part.own;
    if (c === "album") { c = o.tones[Array.isArray(part.album) ? part.album[o.night ? 1 : 0] : part.album]; }

    if (part.on !== undefined) {
        var ground = part.on.charAt(0) === "#" ? part.on : o.made[part.on];
        // As drawn, the screen is right as it is.
        return asked || o.kept[part.on] !== undefined ? readable(c, ground, least) : c;
    }
    // A ground from the album under words of the user's own colour.
    for (var i = 0; asked && i < parts.length; ++i) {
        if (parts[i].on === part.id && own(o, parts[i].id)) { return readable(c, o.made[parts[i].id], parts[i].least || 3); }
    }
    return c;
}

var TAU = Math.PI * 2;

function clamp(x, a, b) { return Math.min(b === undefined ? 1 : b, Math.max(a === undefined ? 0 : a, x)); }
function mix(a, b, t) { return a + (b - a) * t; }
function out(x, p) { return 1 - Math.pow(1 - clamp(x), p === undefined ? 4 : p); }
function inOut(x) { x = clamp(x); return x < 0.5 ? 4 * x * x * x : 1 - Math.pow(-2 * x + 2, 3) / 2; }
function smooth(a, b, x) { x = clamp((x - a) / (b - a)); return x * x * (3 - 2 * x); }
// A number from nothing to one that looks drawn from a hat and is always the
// same for the same question.
function hash(n) { var s = Math.sin(n * 127.1 + 311.7) * 43758.5453; return s - Math.floor(s); }
function two(n) { return (n < 10 ? "0" : "") + n; }

// ---- the order of things -------------------------------------------------------

// Lines and silences in one list, each with when it begins and when it is over,
// in seconds. A silence carries the name of the song, for the screens that would
// otherwise stand empty. A line also has its words with when each is sung, in
// milliseconds of the song, where the lyrics say.
var nothing = { t: -1e6, end: 1e9, text: "", rest: true, l: -1, after: true };

function turnsOf(texts, times, title, timings) {
    var lines = [], blanks = [], i;
    for (i = 0; i < times.length; ++i) {
        var words = (texts[i] || "").replace(/[\u266a\u266b\u266c\u2669]/g, "").trim(), at = times[i] / 1000;
        var told = timings !== undefined && timings[i] !== undefined ? timings[i] : [];
        if (words === "") {
            // A line with no words is the file saying that nobody sings now.
            blanks.push(at);
        } else if (lines.length > 0 && at - lines[lines.length - 1].t < 0.05) {
            lines[lines.length - 1].text = words;
            lines[lines.length - 1].told = told;
        } else {
            lines.push({ t: at, text: words, rest: false, l: lines.length, after: false, end: 0, told: told });
        }
    }
    if (lines.length === 0) {
        return { lines: [], turns: [{ t: -1e6, end: 1e9, text: title, rest: true, l: -1, after: true }] };
    }

    var turns = [{ t: -1e6, end: lines[0].t, text: title, rest: true, l: -1, after: true }];
    for (i = 0; i < lines.length; ++i) {
        var line = lines[i], next = i + 1 < lines.length ? lines[i + 1].t : 1e9, end = next;
        // Long enough to be read and sung, and then the line steps aside
        // rather than standing through the whole of a break.
        var stay = clamp(2.4 + 0.36 * line.text.split(/\s+/).length, 5, 12);
        // Never before its last word has been sung, where that is known.
        if (line.told.length > 0) { stay = Math.max(stay, line.told[line.told.length - 1].startMs / 1000 - line.t + 1.5); }
        if (next - line.t > stay + 3) {
            end = line.t + stay;
        }
        for (var b = 0; b < blanks.length; ++b) {
            if (blanks[b] > line.t + 1 && blanks[b] < end && next - blanks[b] > 3) {
                end = blanks[b];
                break;
            }
        }
        line.end = end;
        line.after = turns[turns.length - 1].rest;
        turns.push(line);
        if (end < next) {
            turns.push({ t: end, end: next, text: title, rest: true, l: i, after: true });
        }
    }
    return { lines: lines, turns: turns };
}

// The last of them to have begun, looked for from where it was last found.
function lastAt(list, T, from) {
    var k = Math.min(Math.max(from, -1), list.length - 1);
    while (k + 1 < list.length && list[k + 1].t <= T) { ++k; }
    while (k >= 0 && list[k].t > T) { --k; }
    return k;
}

// ---- setting a line ------------------------------------------------------------

// Windows' own face is one file with a cut for small print and one for large, and
// has to be asked for the large one.
function cutOf(face, weight) {
    return face === "Segoe UI Variable" ? { "opsz": 36, "wght": weight } : {};
}

// The pieces a line may be broken between: its words, or its letters where it is
// written without spaces.
function piecesOf(text) {
    var list = [], words = text.trim().split(/\s+/);
    for (var i = 0; i < words.length; ++i) {
        if (words[i].length > 6 && /[\u3040-\u30ff\u3400-\u9fff\uf900-\ufaff]/.test(words[i])) {
            var letters = Array.from(words[i]);
            for (var j = 0; j < letters.length; ++j) { list.push({ text: letters[j], space: j === 0 && i > 0 }); }
        } else {
            list.push({ text: words[i], space: i > 0 });
        }
    }
    return list;
}

// The same pieces with when each comes and when it has been sung, in seconds from the
// start of the line: as it is sung, where the lyrics say, and never so late that the line
// is over before it is there. Where they do not they come with the line, one only just
// behind another.
function wordsOf(turn, text) {
    var told = turn.rest || turn.told === undefined ? [] : turn.told, list = [], at = 0, i;
    var last = Math.max(0, turn.end - turn.t - 0.4);
    for (i = 0; i < told.length; ++i) {
        var word = told[i].text.trim(), from = turn.text.indexOf(word, at);
        if (word === "" || from < 0) { continue; }
        list.push({ text: word, space: list.length > 0 && /\s/.test(turn.text.slice(at, from)),
                    s: clamp(told[i].startMs / 1000 - turn.t, 0, last), e: told[i].endMs / 1000 - turn.t });
        at = from + word.length;
    }
    if (list.length > 0) {
        for (i = 0; i < list.length; ++i) {
            if (list[i].e <= list[i].s) { list[i].e = i + 1 < list.length ? list[i + 1].s : list[i].s + 0.7; }
        }
        return { timed: true, list: list };
    }
    list = piecesOf(text);
    for (i = 0; i < list.length; ++i) { list[i].s = list[i].e = i * Math.min(0.045, 0.22 / list.length); }
    return { timed: false, list: list };
}

function joined(pieces, i, j) {
    var s = pieces[i].text;
    for (var n = i + 1; n < j; ++n) { s += (pieces[n].space ? " " : "") + pieces[n].text; }
    return s;
}

// How wide the pieces are on a rule of 200 pixels, measured once for each. Before one there
// is a space, or none, or as many as it says.
function measured(metrics, pieces) {
    var gap = metrics.advanceWidth("n n") - metrics.advanceWidth("nn"), sum = [0];
    for (var i = 0; i < pieces.length; ++i) {
        sum.push(sum[i] + metrics.advanceWidth(pieces[i].text) + gap * Number(pieces[i].space));
    }
    return { sum: sum, gap: gap };
}
function across(rule, pieces, i, j) { return rule.sum[j] - rule.sum[i] - rule.gap * Number(pieces[i].space); }

// Where each piece of a row begins from the start of the row, by its place in the line:
// one after another, or as they are read in a line that is read from the right.
function startsOf(rule, pieces, from, to) {
    var row = [], at = {}, x = 0, i;
    for (i = from; i < to; ++i) { row.push(i); }
    var seen = Singing.seen(row, pieces.map(function (piece) { return piece.text; }));
    seen.forEach(function (n, k) {
        x += k > 0 ? rule.gap * Number(pieces[Math.max(n, seen[k - 1])].space) : 0;
        at[n] = x;
        x += across(rule, pieces, n, n + 1);
    });
    return at;
}

// The pieces in so many rows, each as near to the others in length as can be:
// where each row begins, and the end.
function evenly(rule, pieces, count) {
    var n = pieces.length, full = across(rule, pieces, 0, n) / count, best = [], r, i, j;
    for (r = 0; r <= count; ++r) { best.push([]); }
    best[0][0] = { cost: 0, cut: 0 };
    for (r = 1; r <= count; ++r) {
        for (j = r; j <= n; ++j) {
            for (i = r - 1; i < j; ++i) {
                var p = best[r - 1][i];
                if (!p) { continue; }
                var d = across(rule, pieces, i, j) / full - 1, cost = p.cost + d * d;
                if (!best[r][j] || cost < best[r][j].cost) { best[r][j] = { cost: cost, cut: i }; }
            }
        }
    }
    var cuts = [n];
    for (r = count, j = n; r > 0; --r) { j = best[r][j].cut; cuts.unshift(j); }
    return cuts;
}

// A line set in rows, as large as asked where there is room for it. Large is
// good; a short word in a row of its own is not.
//   size, width, high: how large at most, and the room there is
//   most, lead: how many rows at most, and how far apart
// The line may come as its pieces, and each row says which of them it has. The block keeps
// them, so that the two are never of different lines.
function blockOf(metrics, line, o) {
    var pieces = typeof line === "string" ? piecesOf(line) : line, lead = o.lead || 1.14, best = null, top = -1;
    // Room for something even before the screen has been given its size.
    var room = Math.max(10, o.width), high = o.high ? Math.max(10, o.high) : 1e6;
    if (pieces.length === 0 || pieces[0].text === "") { return { size: o.size, lead: o.size * lead, rows: [], w: 0, h: 0 }; }
    var rule = measured(metrics, pieces), k0 = o.size / 200;
    // A line much longer than usual gets a row or two more.
    var long_ = joined(pieces, 0, pieces.length).length;
    var most = Math.max(1, Math.min(pieces.length, (o.most || 4) + Math.floor(long_ / 60)));
    for (var n = 1; n <= most; ++n) {
        var cuts = evenly(rule, pieces, n), rows = [], max = 0, min = 1e9;
        for (var i = 0; i < n; ++i) {
            var w = across(rule, pieces, cuts[i], cuts[i + 1]) * k0;
            rows.push({ text: joined(pieces, cuts[i], cuts[i + 1]), w: w, from: cuts[i], to: cuts[i + 1] });
            max = Math.max(max, w);
            min = Math.min(min, w);
        }
        var size = Math.min(o.size, o.size * room / Math.max(1, max), high / (n * lead));
        var score = size * (1 - 0.55 * (1 - min / Math.max(1, max))) * (1 + 0.012 * (most - n));
        if (score > top) {
            top = score;
            var k = size / o.size;
            for (var m = 0; m < n; ++m) { rows[m].w *= k; }
            best = { size: size, lead: size * lead, rows: rows, w: max * k, h: size * lead * n, pieces: pieces };
        }
    }
    return best;
}
// The base line of row i when the block's middle stands at y.
function baseOf(b, y, i) { return y - b.h / 2 + b.lead * (i + 0.5) + b.size * 0.35; }

// Where each piece of a block stands, from its middle: its left edge, how wide it is
// and its base line.
function placesOf(metrics, pieces, block) {
    var list = [], rule = measured(metrics, pieces), k = block.size / 200;
    block.rows.forEach(function (row, r) {
        var at = startsOf(rule, pieces, row.from, row.to);
        for (var i = row.from; i < row.to; ++i) {
            list.push({ text: pieces[i].text, s: pieces[i].s, row: r, y: baseOf(block, 0, r),
                        x: -row.w / 2 + at[i] * k, w: across(rule, pieces, i, i + 1) * k });
        }
    });
    return list;
}

// A line set as a poster: rows all as wide as the box, and together as high. The line
// may come as its pieces, and each row has its own of them and says where they begin.
function posterOf(metrics, line, w, h, gap) {
    var pieces = typeof line === "string" ? piecesOf(line) : line, best = 99, found = [];
    if (pieces.length === 0 || pieces[0].text === "") { return found; }
    var rule = measured(metrics, pieces);
    var most = Math.min(6 + Math.floor(joined(pieces, 0, pieces.length).length / 60), pieces.length);
    for (var n = 1; n <= most; ++n) {
        var cuts = evenly(rule, pieces, n), rows = [], all = 0, large = 0, small = 1e9, i;
        for (i = 0; i < n; ++i) {
            var t = joined(pieces, cuts[i], cuts[i + 1]), ink = metrics.tightBoundingRect(t);
            var own = w * ink.height / Math.max(1, ink.width), tall = clamp(own, 0, h * 0.62);
            large = Math.max(large, own);
            small = Math.min(small, own);
            rows.push({ text: t, ink: ink, y: 0, h: tall, from: cuts[i], pieces: pieces.slice(cuts[i], cuts[i + 1]) });
            all += tall;
        }
        var k = (h - gap * (n - 1)) / all, off = Math.abs(Math.log(k)) + (k > 1 ? 0.12 : 0);
        // A letter or two in a row of its own would be a wall, not a word.
        off += Math.max(0, Math.log(large / Math.max(1, small)) - 1.1) * 1.5;
        if (off < best) {
            best = off;
            var s = clamp(k, 0.62, 1.75), y = (h - all * s - gap * (n - 1)) / 2;
            for (i = 0; i < n; ++i) { rows[i].h *= s; rows[i].y = y; y += rows[i].h + gap; }
            found = rows;
        }
    }
    return found;
}

// The same with each piece where it stands from the corner of the box.
function posterPiecesOf(metrics, pieces, w, h, gap) {
    return posterOf(metrics, pieces, w, h, gap).reduce(function (list, row) {
        return list.concat(rowPiecesOf(metrics, row, w, row.h).map(function (piece) { piece.y += row.y; return piece; }));
    }, []);
}
// And of one row, pulled out to a box of that size: the start of the base line of each,
// how much larger than on a rule of 200 pixels it is across and up, and how wide that is.
// In a box it does not fill it stands in the middle, or at the left edge.
function rowPiecesOf(metrics, row, w, h, atLeft) {
    var tall = h / Math.max(1, row.ink.height), wide = Math.min(w / Math.max(1, row.ink.width), tall * 1.9);
    var x = (atLeft ? 0 : (w - row.ink.width * wide) / 2) - row.ink.x * wide;
    var rule = measured(metrics, row.pieces), at = startsOf(rule, row.pieces, 0, row.pieces.length);
    return row.pieces.map(function (piece, i) {
        return { text: piece.text, s: piece.s, x: x + at[i] * wide, y: -row.ink.y * tall, wide: wide, tall: tall,
                 w: across(rule, row.pieces, i, i + 1) * wide, ink: row.ink };
    });
}

// A line shouted back row by row until the screen is full: as many rows as fit
// without pressing the letters flat. A line too long for one row is so many rows
// to a shout, and one too short for one is said more than once in it. The line may come as
// its pieces, and each row has its own of them.
//   rows: the rows of one shout, with the ink of each      times: how many shouts
function chantOf(metrics, line, w, h) {
    var pieces = typeof line === "string" ? piecesOf(line) : line, found = { rows: [], times: 0 };
    if (pieces.length === 0 || pieces[0].text === "") { return found; }
    var rule = measured(metrics, pieces);
    for (var n = 1; n <= Math.min(4, pieces.length); ++n) {
        var cuts = evenly(rule, pieces, n), rows = [], tall = 1e9;
        for (var i = 0; i < n; ++i) {
            var t = joined(pieces, cuts[i], cuts[i + 1]), ink = metrics.tightBoundingRect(t);
            var own = w * ink.height / Math.max(1, ink.width), said = 1;
            // As high as it is wide would be a wall of three letters.
            while (own / said > h * 0.52 && said < 6) { ++said; }
            if (said > 1) {
                t = new Array(said + 1).join(t + "  ").trim();
                ink = metrics.tightBoundingRect(t);
                own = w * ink.height / Math.max(1, ink.width);
            }
            tall = Math.min(tall, own);
            var its = pieces.slice(cuts[i], cuts[i + 1]), all = its;
            for (; said > 1; --said) { all = all.concat(Object.assign({}, its[0], { space: 2 }), its.slice(1)); }
            rows.push({ text: t, ink: ink, pieces: all });
        }
        var fit = h / (tall * 1.12 + 26);
        found = { rows: rows, times: clamp(Math.round(fit / n), n === 1 ? 3 : 2, Math.max(2, Math.floor(7 / n))) };
        if (fit < 8.5) { break; }
    }
    return found;
}

// Where the sheet of a stencil holds the insides of its letters: a bar down
// through the round ones and across the ones with arms, as the letters stand on a
// rule of 200 pixels, from the start of their base line.
function bridgesOf(metrics, text) {
    var list = [], letters = Array.from(text);
    for (var i = 0; i < letters.length; ++i) {
        var from = metrics.advanceWidth(letters.slice(0, i).join("")), wide = metrics.advanceWidth(letters[i]);
        if (/[ABDOPQRSCGUÇĞÖŞÜÂÀÁÄÅ0689]/.test(letters[i])) {
            list.push({ down: true, x: from + wide / 2, w: 0 });
        } else if (/[EFHKNÉÈÊÑ]/.test(letters[i])) {
            list.push({ down: false, x: from, w: wide });
        }
    }
    return list;
}

// ---- colours from a cover ------------------------------------------------------

// The handful of colours a screen is drawn in, each for one use and light or
// dark enough for it whatever the cover is:
//   deep  a dark ground, or words on a light one
//   mid   a middle tone that can still be read on white
//   light a light ground        pale  words on a dark ground
//   hot   the cover's own loud colour        soft  the same, lighter
function tonesOf(palette, accent) {
    var list = [], i;
    for (i = 0; palette && i < palette.length; ++i) { list.push(palette[i]); }
    if (list.length === 0) {
        return { deep: "#1c2a35", mid: "#3f6675", light: "#e4eaeb", pale: "#f6f2ec", hot: "#df6547", soft: "#efb7a0" };
    }

    var main = list[0], live = -1;
    for (i = 0; i < list.length; ++i) {
        var c = list[i], much = c.hslSaturation * (1 - Math.abs(2 * c.hslLightness - 1));
        if (much > live) { live = much; main = c; }
    }
    if (accent && accent.a > 0) { main = accent; }

    // Another colour of the cover, as far round the wheel from it as there is.
    var second = main, far = 0.04;
    for (i = 0; i < list.length; ++i) {
        var d = Math.abs(list[i].hslHue - main.hslHue);
        d = Math.min(d, 1 - d) * (list[i].hslSaturation > 0.18 ? 1 : 0);
        if (d > far) { far = d; second = list[i]; }
    }
    var dark = list[list.length - 1];
    if (dark.hslSaturation < 0.1 || dark.hslHue < 0) { dark = main; }

    // A cover with no colour in it stays without.
    var of = function (c, low, high, l) {
        var s = c.hslSaturation < 0.12 || c.hslHue < 0 ? Math.min(0.05, c.hslSaturation) : clamp(c.hslSaturation, low, high);
        return Qt.hsla(Math.max(0, c.hslHue), s, l, 1);
    };
    return { deep: of(dark, 0.25, 0.55, 0.16), mid: of(second, 0.3, 0.6, 0.34), light: of(second, 0.2, 0.45, 0.905),
             pale: of(main, 0.3, 0.7, 0.955), hot: of(main, 0.45, 0.85, 0.55), soft: of(main, 0.4, 0.8, 0.77) };
}
