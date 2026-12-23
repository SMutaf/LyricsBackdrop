import QtQuick
import QtQuick.Effects

import lw.view

import "card_specs.js" as Specs

// The card the words can sit in: the album art of the song that is playing,
// the words being sung under it, and what is playing along its foot.
//
// It holds nothing of its own. The art is the one the player hands over for
// the song that is on, and the words are drawn into the room this leaves
// for them by the view, live, as they are sung: a card is a frame, not a
// picture of a song, and nothing of it is kept or saved.
//
// It decides its own shape -- how wide against how tall, where the art goes,
// where the words go and in what type and ink -- and says so through the
// read-only properties near the top, which the view reads to place them.
//
//   vinyl     a turntable from above, light or dark as the wallpaper is, the
//             cover the record's label and the words beside it
//   polaroid  a photograph: the cover in a white frame with a deep foot, the
//             words written into the foot by hand, the song in a corner
//   letter    a letter: no cover, the words on old paper inside a double
//             border, the song's name at the head and the singer's seal in
//             red at the foot
//   glass     wide: calm frosted glass over the wallpaper, the cover set into
//             it at the left and the words on it at the right
Item {
    id: card

    // --- what it is told -----------------------------------------------------

    property string look: "vinyl"

    // The art of the song that is playing and the colour taken from it.
    // Either may be missing; a card without them still looks like one.
    property url artwork
    property color accent: "transparent"

    // What is playing, and how far through it, from nothing to one.
    property string title: ""
    property string artist: ""
    property real progress: 0

    // How round, how much shadow, and how much of the cover's colour.
    property real radius: 14
    property real shadow: 0.6
    property real tint: 0.85

    // Whether a song is playing, which turns the record.
    property bool spinning: false

    // True while the card waits behind the last song's to be dealt: a look
    // that turns to the new album's colour can keep the old one till then,
    // and turn in sight.
    property bool waiting: false

    // Turned in space by the view, as a tape or a player is: drawn the way a
    // crooked card is, larger and with a clear margin, so that its edges
    // come out smooth rather than stepped once turned.
    property bool turned: false

    // What the music is doing, for the cards with a meter on them: bass,
    // mid, treble and the spectrum's bands, and whether anything is
    // listening at all. Null, and the meters rest.
    property var rhythm: null

    // How far through the words: the line being sung and how many there are.
    property int lineNumber: 0
    property int lineCount: 0

    // The lines near the one being sung, for a card with places of its own
    // for them; none for lyrics that do not say when a line is sung. Before
    // the first of them the first one leads, as it does in the words.
    readonly property bool timed: card.song !== null && card.song.hasSyncedLyrics === true
    function lineBy(by) {
        if (!card.timed) {
            return "";
        }
        const at = Math.max(0, card.song.activeLineIndex) + by;
        return at >= 0 && at < card.song.lines.length ? card.song.lines[at] : "";
    }

    // Whether the song is in Turkish, whose small i has a capital of its own.
    readonly property bool turkish: Specs.isTurkish(card.title + " " + card.artist + " "
                                                    + (card.song !== null ? card.song.lines.join(" ") : ""))
    function capitals(text) {
        return Specs.capitals(text, card.turkish);
    }

    // Whether what is on the card may move as it changes.
    property bool moves: false

    // --- what it says about itself -------------------------------------------

    // All of it from the table the view reads too.
    readonly property var style: Specs.style(card.look)
    readonly property var parts: Specs.parts(card.look, card.width, card.height)

    readonly property real aspect: card.style.aspect
    readonly property real fontPx: card.parts.font
    readonly property string fontFamily: card.style.family
    readonly property int fontWeight: card.style.weight
    readonly property string textAlignment: card.style.align
    readonly property color ink: card.style.ink
    readonly property color inkQuiet: card.style.quiet
    readonly property rect wordsArea: Specs.wordsArea(card.look, card.width, card.height)

    // Where its colour comes from: "own", as the card is drawn; "album",
    // the cover's; "custom", the one the user chose.
    // Only a card with a colour of its own, not the cover's, has one to
    // choose; the rest are the album's colour whatever was chosen.
    // An LED board with only its lit lamps: no frame, no dark lamps, no
    // shadow.
    property bool bare: false
    readonly property bool bareBoard: card.bare && card.look === "led"

    // An LED board's lamps: lit ones standing out from the wallpaper behind
    // each, and the unlit ones' colour and strength.
    property bool ledContrast: false
    property color unlitColour: "#ffb03d"
    property real unlitStrength: 0.07
    readonly property color unlit: card.bareBoard ? "transparent"
                                   : Qt.rgba(card.unlitColour.r, card.unlitColour.g, card.unlitColour.b,
                                             card.unlitStrength)
    readonly property bool standsOut: card.ledContrast && card.bareBoard && card.behind.length > 0

    property string colourChoice: "own"
    property string colourSource: "album"
    readonly property bool ownColour: ["cyber", "cybershard", "cybersign", "led", "hifi", "deck", "cassette"].indexOf(card.look) >= 0
    readonly property bool albumColour: ["vinyl", "glass", "terminal", "brutal", "tape", "tapeclear", "tapepocket",
                                         "player", "capsule", "capsuleclassic",
                                                   "festival", "pass", "swiss", "float", "jukebox", "seven"].indexOf(card.look) >= 0
    readonly property string colourMode: card.ownColour ? card.colourChoice
                                       : card.albumColour && card.colourSource === "custom" ? "custom" : "own"
    // The colour chosen, kept apart for the two kinds of card.
    property color ownCustomColour: "#e2794f"
    property color pickedColour: "#e2794f"
    readonly property color customColour: card.ownColour ? card.ownCustomColour : card.pickedColour

    readonly property color album: card.accent.a > 0 ? card.accent : "#5b6b8c"

    // The colour the cards that take the cover's colour take: the cover's,
    // unless one was chosen.
    readonly property color base: card.colourMode === "custom" ? card.customColour
                                : card.blending ? card.harmonized(card.album) : card.album

    // --- blending with the desktop ---------------------------------------------

    // Asked for, and what there is to blend with: the wallpaper's colour,
    // when it has one, or the desktop's own where there is no picture on it.
    property bool blend: false
    property color desktop: "transparent"

    // The colours the cover is made of, lightest first, for the cards that
    // show them.
    property var palette: []
    // The sheet music's notes marching with the song, and the
    // psychedelic poster's rings turning; both may be stilled.
    property bool notesMove: true
    property bool hypnotic: true
    // What is playing it, for a card that says how long it has been on.
    property var song: null
    // Where the festival poster puts the cover, if anywhere.
    property string festivalCover: "hills"
    property color wallpaper: "transparent"
    // How light the wallpaper is, from nought to one.
    property real wallLight: 0
    readonly property real wallBright: {
        const at = Math.max(0, Math.min(1, (card.wallLight - 0.34) / 0.2));
        return at * at * (3 - 2 * at);
    }
    // How much of the effect's full blur to use so that it reaches a given
    // share of the card's height. The effect's own reach stays at its
    // largest, 64 pixels: changed while it runs, the blur is lost and a hard
    // dark band is drawn round the card instead.
    function blurShare(share) {
        return Math.max(0.05, Math.min(1, card.height * share / 64));
    }

    readonly property bool blending: card.blend && !card.ownLight

    // The looks that blending leaves alone: screens and lamps, which give
    // light rather than catch the room's; glass, which already shows what
    // is behind it; and the flat, hard-edged graphic one, whose whole point
    // is that nothing about it is soft or lit. The settings keep the same
    // list, in property_schema.cpp, to offer the switch only where it works.
    readonly property bool ownLight: ["terminal", "cyber", "cybershard", "cybersign", "led", "glass", "capsule", "brutal"].indexOf(card.look) >= 0

    // The colour of the room the card is in. A black and white photograph has
    // none to give, and is a grey room, as light as it is.
    readonly property color room: card.wallpaper.a > 0 ? card.wallpaper
                                : card.desktop.a > 0 ? card.desktop : Qt.hsla(0, 0, card.wallLight, 1)
    // Its hue, in turns, and how much colour it has.
    readonly property real wallHue: Math.max(0, card.room.hslHue)
    readonly property real wallSaturation: card.room.hslSaturation
    function richer(by, most) {
        return card.wallSaturation < 0.08 ? card.wallSaturation : Math.min(most, card.wallSaturation + by);
    }

    // A colour turned towards the wallpaper's hue: half the way, and never
    // more than fifteen degrees, so the cover's colour stays itself but
    // looks lit by the same room. A grey has no hue to turn.
    function harmonized(colour) {
        if (colour.hslSaturation < 0.08 || card.wallSaturation < 0.08) {
            return colour;
        }
        let gap = card.wallHue - colour.hslHue;
        gap -= Math.round(gap);
        const turn = Math.max(-15 / 360, Math.min(15 / 360, gap / 2));
        let hue = colour.hslHue + turn;
        hue -= Math.floor(hue);
        return Qt.hsla(hue, colour.hslSaturation, colour.hslLightness, colour.a);
    }

    // The shadow in the wallpaper's own darkest colour, not in black: a
    // shadow on a blue wall is a darker blue.
    readonly property color shadowTone: card.blending
                                        ? Qt.hsla(card.wallHue, card.richer(0.15, 0.7), 0.08, 1)
                                        : "black"
    // The room's light falling on the card, as bright as the room is: on a
    // dark desktop a bright one would be a mist over the card.
    readonly property color roomLight: card.blending
                                       ? Qt.hsla(card.wallHue, card.richer(0.2, 0.85),
                                                 Math.min(0.74, 0.26 + 0.7 * card.wallLight), 1)
                                       : "transparent"
    // How dark the room is, from nought to one: white paper in a dark room is
    // not white.
    readonly property real gloom: card.blending ? Math.max(0, 1 - card.wallLight / 0.42) : 0
    // Whether the card itself is dark, which its light words tell. A dark
    // thing gives little of the light back, and needs no dimming.
    readonly property bool darkFace: card.wordsInk.hslLightness > 0.6
    readonly property real lightTaken: card.darkFace ? 0.12 : 0.28

    // A colour a card is drawn in of its own -- an LED's amber, a deck's
    // lamps -- as the colour setting has it: as drawn; in the cover's hue,
    // as bright and as rich as drawn so it still reads; or the one chosen.
    // A colour that only shades the main one (keep) keeps its own
    // brightness whatever is chosen.
    function keyed(designed, keep) {
        const drawn = Qt.color(designed);
        if (card.colourMode === "own") {
            return drawn;
        }
        const from = card.colourMode === "custom" ? card.customColour : card.album;
        if (card.colourMode === "custom" && !keep) {
            return Qt.rgba(from.r, from.g, from.b, drawn.a);
        }
        if (from.hslSaturation < 0.08) {
            // A grey cover: keep the card's own colour, as a grey lamp is
            // no lamp at all.
            return card.colourMode === "custom"
                   ? Qt.hsla(drawn.hslHue, 0, drawn.hslLightness, drawn.a) : drawn;
        }
        return Qt.hsla(from.hslHue,
                       card.colourMode === "custom" ? from.hslSaturation : Math.max(0.55, drawn.hslSaturation),
                       drawn.hslLightness, drawn.a);
    }

    // --- the cover's colours, for the cards drawn in all of them ---------------

    // Five of them, lightest first. A cover with fewer in it, or none, and a
    // colour chosen in its place, are filled out with shades of the one.
    readonly property var tones: {
        const found = [];
        if (card.colourMode !== "custom" && card.palette) {
            for (let i = 0; i < Math.min(5, card.palette.length); ++i) {
                found.push(Qt.color(card.palette[i]));
            }
        }
        const steps = [0.72, 0.56, 0.42, 0.3, 0.18];
        for (let i = 0; found.length < 5; ++i) {
            found.push(Qt.hsla(Math.max(0, card.base.hslHue), card.base.hslSaturation, steps[i], 1));
        }
        return found.sort((a, b) => b.hslLightness - a.hslLightness);
    }

    // The most colourful of them.
    readonly property color loudest: {
        const loud = c => c.hslSaturation * (1 - Math.abs(c.hslLightness - 0.5));
        return card.tones.reduce((best, c) => loud(c) > loud(best) ? c : best);
    }

    // A colour as a light would show it: as light as said, and rich, unless it
    // is a grey, which stays one.
    function lit(colour, light) {
        const c = Qt.color(colour);
        const grey = c.hslHue < 0 || c.hslSaturation < 0.1;
        return Qt.hsla(grey ? 0 : c.hslHue, grey ? 0 : Math.max(0.6, Math.min(0.96, c.hslSaturation)), light, 1);
    }

    // The two a meter or a ring runs between, both light enough for dark glass.
    readonly property color sparkLow: card.lit(card.loudest, 0.65)
    readonly property color sparkHigh: card.lit(card.tones[0], Math.max(0.7, Math.min(0.84, card.tones[0].hslLightness)))

    // The psychedelic poster's inks, the darkest first: a deep one, the
    // loudest, a sunny one, one as far round from the loudest as the cover has
    // besides those, and a cream.
    readonly property var inks: {
        const far = (a, b) => {
            const gap = Math.abs(a.hslHue - b.hslHue);
            return Math.min(gap, 1 - gap);
        };
        const ink = (c, rich, light) => {
            const grey = c.hslHue < 0 || c.hslSaturation < 0.1;
            return Qt.hsla(grey ? 0 : c.hslHue, grey ? 0 : Math.max(rich, c.hslSaturation), light, 1);
        };
        const colours = card.tones.filter(c => c.hslHue >= 0 && c.hslSaturation >= 0.15);
        const pool = colours.length > 0 ? colours : card.tones;
        const hot = card.loudest;
        const sun = pool[0];
        const other = pool.slice(1, card.tones.indexOf(pool[pool.length - 1]) === 4 ? -1 : undefined)
                          .reduce((best, c) => far(c, hot) > far(best, hot) ? c : best, hot);
        return [ink(card.tones[4], 0.45, 0.13), ink(hot, 0.85, 0.6), ink(sun, 0.9, 0.69),
                ink(other, 0.6, 0.46), ink(sun, 0.95, 0.88)];
    }

    // --- the turntable's plinth -------------------------------------------------

    // Light on a light wallpaper, dark on a dark one, with a breath of the
    // wallpaper's colour and of the cover's in it; or in the colour chosen.
    readonly property real plinthBright: card.wallBright > 0.5 ? 1 : 0
    readonly property color plinthRoom: card.wallpaper.a > 0 ? card.wallpaper : card.album
    readonly property color plinthOwn: card.colourMode === "custom"
                                       ? Qt.rgba(card.customColour.r, card.customColour.g, card.customColour.b,
                                                 0.4 + 0.6 * card.tint)
                                       : Qt.rgba(card.base.r, card.base.g, card.base.b, 0.08 * card.tint)

    function luminance(c) {
        return 0.2126 * Math.pow(c.r, 2.2) + 0.7152 * Math.pow(c.g, 2.2) + 0.0722 * Math.pow(c.b, 2.2);
    }
    // Whether dark words read better on it than light ones do.
    readonly property bool plinthPale: {
        const plain = card.plinthBright > 0.5 ? 0.78 : 0.03;
        const own = card.plinthOwn;
        return plain + (card.luminance(own) - plain) * own.a > 0.19;
    }

    // --- the capsule's outline --------------------------------------------------

    // Two drops run into one: the round one's middle and radius, where the
    // long one starts and half its height; and how round the neck between
    // them is. In pixels, from the card's middle.
    readonly property real capsuleUnit: card.height / 168
    readonly property vector4d capsuleDrops: Qt.vector4d(card.height / 2 - card.width / 2, card.height / 2,
                                                         178 * card.capsuleUnit - card.width / 2,
                                                         72 * card.capsuleUnit)
    readonly property real capsuleNeck: 26 * card.capsuleUnit

    // The gradient card's colours drifting, once round in fifty seconds: here
    // and not in its own file because the light it throws drifts with them.
    property real drift: 0
    NumberAnimation on drift {
        from: 0
        to: Math.PI * 2
        duration: 50000
        loops: Animation.Infinite
        running: card.look === "gradient" && card.spinning
    }

    // The words' colours on the cards whose words are lit in the card's own
    // colour; the rest keep the ink of their paper or glass.
    readonly property color wordsInk: card.look === "led" ? card.keyed(card.style.ink, false)
                                    : card.look === "hifi" && card.colourMode !== "own"
                                      ? Qt.tint("#f6f6f6", Qt.rgba(card.glowColour.r, card.glowColour.g, card.glowColour.b, 0.25))
                                    : card.look === "vinyl" ? card.plinthInk
                                    : card.look === "psych" ? card.inks[4]
                                    : card.style.ink
    readonly property color wordsQuiet: card.look === "led" || card.look === "cyber" ? card.keyed(card.style.quiet, true)
                                      : card.look === "hifi" && card.colourMode !== "own"
                                        ? Qt.rgba(card.glowColour.r, card.glowColour.g, card.glowColour.b, 0.45)
                                      : card.look === "vinyl" ? card.plinthInk
                                      : card.look === "psych" ? card.inks[4]
                                      : card.style.quiet
    // What the words are printed on, for a row of them left out of a block of
    // the ink.
    readonly property color wordsGround: Specs.flatColour(card.base)
    readonly property color plinthInk: card.plinthPale
                                       ? Qt.hsla(Math.max(0, card.plinthRoom.hslHue),
                                                 Math.min(0.5, card.plinthRoom.hslSaturation), 0.13, 1)
                                       : "#eef2f5"
    // The glow round words behind lit glass.
    readonly property color glowColour: card.keyed("#7fe0ff", false)

    // What is behind the card, from the back forward, for the glass to be
    // seen through. Empty, and the glass stands on the cover's colour.
    property var behind: []

    // The card is drawn into pictures that are then rounded, shadowed and,
    // for the note, turned. A card that stands straight is drawn one pixel
    // of the picture to one of the screen, which is as sharp as it can be:
    // anything else has to be shrunk again and softens. A turned one is
    // drawn at twice that and smoothed down, or its edges and letters step
    // from one row of pixels to the next.
    readonly property real sharpScale: card.rotation !== 0 || card.turned ? 2 : 1
    // One with nothing round it has room for the shadows of what lies on it.
    readonly property real bleed: card.look === "float" || card.look === "seven" ? Math.ceil(card.width * (card.look === "seven" ? 0.054 : 0.045))
                                  : card.rotation !== 0 || card.turned ? 4 : 0
    readonly property size sharpSize: Qt.size(Math.max(1, Math.ceil((card.width + card.bleed * 2) * Screen.devicePixelRatio * card.sharpScale)),
                                              Math.max(1, Math.ceil((card.height + card.bleed * 2) * Screen.devicePixelRatio * card.sharpScale)))

    // What the glass is tinted with: the wallpaper's own colour, deep, with as
    // much of the cover's in it as asked; or the colour chosen, as deep. White
    // words read on it whatever is behind.
    readonly property color glassTint: {
        const room = card.wallpaper.a > 0
                     ? Qt.hsla(card.wallHue, card.wallSaturation < 0.08 ? card.wallSaturation
                                             : Math.min(0.78, card.wallSaturation * 1.5 + 0.08),
                               0.09 + 0.12 * card.wallBright, 1)
                     : Qt.color("#1c1e24");
        const own = Qt.hsla(Math.max(0, card.base.hslHue), Math.min(0.8, card.base.hslSaturation),
                            Math.min(0.2, card.base.hslLightness), 1);
        return Qt.tint(room, Qt.rgba(own.r, own.g, own.b, (card.colourMode === "custom" ? 1 : 0.18) * card.tint));
    }

    // Glass with nothing behind it to be seen through: the cover's colour,
    // quietened so that white words read on it.
    readonly property color glassMiddle: Qt.tint(Qt.darker(card.base, 1.9),
                                                 Qt.rgba(0.35, 0.3, 0.55, 0.35 * (1.0 - card.tint)))

    // Corners: paper is only a little round, a ticket and a note have their
    // own shape, and the rest are as round as asked.
    readonly property real corner: card.look === "polaroid" ? Math.round(card.width * 7 / 640)
                                   : card.look === "ticket" ? card.drawnCorner(card.width * 16 / 1180)
                                   : card.look === "letter" || card.look === "minimal" || card.look === "note"
                                   || card.look === "booklet" || card.look === "strip"
                                   || card.look === "setlist"
                                   || card.look === "festival" || card.look === "swiss"
                                   || card.look === "letterpress" || card.look === "zine"
                                   || card.look === "palette"
                                   || card.look === "sheet"
                                   ? Math.min(card.radius, 4)
                                   : card.look === "brutal" || card.look === "receipt" ? 0
                                   : card.look === "cd" || card.look === "hifi"
                                   ? Math.min(card.radius, 8)
                                   : card.look === "terminal" ? Math.round(card.width * 14 / 1080)
                                   : card.look === "led" ? Math.round(card.width * 12 / 1300)
                                   : card.look === "marquee" ? Math.round(card.width * 16 / 1240)
                                   : card.look === "jukebox" ? Math.round(card.width * 34 / 980)
                                   : card.look === "cassette" ? Math.min(card.radius, Math.round(card.width * 0.018))
                                   : card.look === "holo" ? Math.min(card.radius, Math.round(card.width * 0.045))
                                   : card.look === "pocket" ? Math.round(card.width * 0.1)
                                   : card.look === "tape" ? Math.round(card.width * 46 / 1100)
                                   : card.look === "tapeclear" ? Math.round(card.width * 0.035)
                                   : card.look === "tapepocket" ? Math.round(card.width * 0.05)
                                   // As they are drawn at the setting as it comes,
                                   // and rounder or squarer with it.
                                   : card.look === "glass" ? card.drawnCorner(card.height * 52 / 456)
                                   : card.look === "vinyl" ? card.drawnCorner(card.height * 40 / 540)
                                   : card.look === "gradient" ? card.drawnCorner(card.width * 64 / 620)
                                   : card.look === "cinemawide" ? Math.round(card.height * 26 / 486)
                                   : card.look === "player" ? Math.round(card.width * 48 / 520)
                                   : card.look === "psych" ? Math.round(card.width * 12 / 600)
                                   // A pill: its ends half circles.
                                   : card.look === "capsule" || card.look === "capsuleclassic" ? card.height / 2
                                   : card.look === "pass" ? Math.round(card.width * 0.04)
                                   : card.look === "vu" ? Math.min(card.radius, 10)
                                   // Nothing round them to round.
                                   : card.look === "float" || card.look === "seven" || card.look === "fold" ? 0
                                   : card.look === "deck" ? Math.min(card.radius, Math.round(card.width * 0.008))
                                   // A screen in a dark room: its edge is square.
                                   : card.look === "cinema" ? 0
                                   : card.look === "cybersign" ? Math.round(card.width * 0.02)
                                   : card.radius

    function drawnCorner(usual) {
        return Math.round(Math.min(card.width / 2, card.height / 2, usual * card.radius / 14));
    }

    // Lying a little crooked, as a thing put down by hand does.
    rotation: card.look === "note" ? -1.6 : card.look === "setlist" ? -1.2
            : card.look === "pass" ? -3 : card.style.turn !== undefined ? card.style.turn : 0

    // Neo-brutalism throws no soft shadow but a hard block of black.
    readonly property bool hardShadow: card.look === "brutal"

    // The looks that are not a card but things lying on the wallpaper, each
    // casting its own shadow: no card's shadow round them.
    readonly property bool frameless: card.look === "float" || card.look === "seven" || card.look === "fold"

    // --- what is behind -------------------------------------------------------

    // What is on the desktop exactly where the card is, for an LED board
    // whose lamps stand out from it: the things behind, copied in order.
    Item {
        id: behindExact

        width: card.width
        height: card.height
        visible: false

        Repeater {
            model: card.standsOut ? card.behind : []

            ShaderEffectSource {
                required property Item modelData

                // Where the card is on it. Read again whenever the card
                // moves or changes size.
                readonly property rect place: {
                    void (card.x + card.y + card.width + card.height);
                    const at = card.mapToItem(modelData, 0, 0);
                    return Qt.rect(at.x, at.y, card.width, card.height);
                }

                anchors.fill: parent
                sourceItem: modelData
                sourceRect: place
                hideSource: false
                live: true
                smooth: true
            }
        }
    }
    ShaderEffectSource {
        id: behindPicture

        width: card.width
        height: card.height
        visible: false
        sourceItem: card.standsOut ? behindExact : null
        hideSource: false
        live: true
        smooth: true
    }
    // For the lamps: the picture, and how far they stand out from it.
    readonly property var behindLamps: behindPicture
    readonly property real against: card.standsOut ? 1 : 0

    // --- the light it throws ---------------------------------------------------

    // Some cards are bright enough to light the wallpaper round them, and
    // under two there is nothing but a soft shade of it.
    readonly property var lights: ({ gradient: fieldLight, cinemawide: filmLight, marquee: bulbLight, led: lampLight,
                                     cyber: neonLight, float: floatVeil, seven: sevenVeil })
    Loader {
        anchors.fill: parent
        active: card.lights[card.look] !== undefined && !card.bareBoard && !(card.frameless && card.blending)
        sourceComponent: active ? card.lights[card.look] : null
        onLoaded: item.card = card
    }
    Component {
        id: bulbLight

        CardGlow {
            reach: card.height * 0.12
            strengthOnLight: 0.2
            strengthOnDark: 0.3
            lamp: true

            Rectangle {
                anchors.fill: parent
                color: "#ffb85c"
            }
        }
    }
    Component {
        id: lampLight

        CardGlow {
            reach: card.height * 0.13
            strengthOnLight: 0.18
            strengthOnDark: 0.15
            lamp: true

            Rectangle {
                anchors.fill: parent
                color: card.keyed("#ffa42e", false)
            }
        }
    }
    Component {
        id: neonLight

        Item {
            id: neon

            property Item card

            readonly property real unit: neon.width / 1180
            readonly property real room: 110

            ShaderEffect {
                x: -neon.room * neon.unit
                y: -neon.room * neon.unit
                width: (1180 + neon.room * 2) * neon.unit
                height: (660 + neon.room * 2) * neon.unit

                property real room: neon.room
                property real px: 1 / neon.unit
                property real along: 0
                property real strength: neon.card === null ? 0 : 0.72 - 0.24 * neon.card.wallBright
                property color low: neon.card !== null ? neon.card.keyed("#00e5ff", false) : "#00e5ff"
                property color high: "#ff2d95"

                fragmentShader: "qrc:/lw/view/card_neon.frag.qsb"
            }
        }
    }
    Component {
        id: floatVeil

        Item {
            id: under

            property Item card
            readonly property real u: under.width / 1280

            CardVeil {
                card: under.card
                x: -460 * under.u
                y: -330 * under.u
                width: 2160 * under.u
                height: 1190 * under.u
                blur: 60 * under.u
                held: Qt.vector4d(0.33, 0.66, 0.4, 0.62)
                opacity: under.card !== null ? Math.min(1, under.card.shadow / 0.5) : 1
            }
        }
    }
    Component {
        id: sevenVeil

        Item {
            id: below

            property Item card
            readonly property real u: below.width / 940

            CardVeil {
                card: below.card
                x: -420 * below.u
                y: 330 * below.u
                width: 1740 * below.u
                height: 620 * below.u
                blur: 54 * below.u
                held: Qt.vector4d(0.36, 0.65, 0.42, 0.58)
                opacity: below.card !== null ? Math.min(1, below.card.shadow / 0.5) : 1
            }
        }
    }
    Component {
        id: fieldLight

        CardGlow {
            reach: card.height * 0.14
            strengthOnLight: 0.34
            strengthOnDark: 0.62

            CardField {
                anchors.fill: parent
                tones: card.tones
                drift: card.drift
                held: 0.5
                grain: 0
            }
        }
    }
    Component {
        id: filmLight

        CardGlow {
            reach: card.height * 0.17
            strengthOnLight: 0.2
            strengthOnDark: 0.4

            CardCover {
                anchors.fill: parent
                art: card.artwork
                colour: card.base
            }
        }
    }

    // --- the shadow ------------------------------------------------------------

    CardShape {
        id: shadowShape

        anchors.fill: parent
        look: card.look
        radius: card.corner
        tear: card.parts.tear
        notch: card.parts.notch
        cut: card.parts.cut
        drops: card.capsuleDrops
        neck: card.capsuleNeck
        colour: "black"
    }

    // The shape as the shadows' source: a live copy that hides the shape
    // itself. Hidden outright, with a layer of its own, the shape was not
    // drawn again when the card changed size, and the shadow stayed at the
    // old size -- a hard dark band under a card made smaller.
    ShaderEffectSource {
        id: shadowSource

        anchors.fill: parent
        sourceItem: shadowShape
        hideSource: true
        live: true
        smooth: true
        visible: false
    }

    // The shadows are made again whenever the card has settled at a new
    // size: the effect keeps the size it was first drawn at, and a card
    // made larger got a hard dark band under it, a card made smaller a
    // shadow that stopped halfway down.
    property string shadowSize: ""

    Timer {
        id: shadowSettle

        interval: 150
        onTriggered: card.shadowSize = card.width + "x" + card.height
    }
    onWidthChanged: shadowSettle.restart()
    onHeightChanged: shadowSettle.restart()

    Repeater {
        model: card.shadowSize !== "" ? [card.shadowSize] : []

        Item {
            anchors.fill: parent

            MultiEffect {
                anchors.fill: parent

                visible: card.shadow > 0 && !card.hardShadow && !card.frameless
                opacity: card.bareBoard ? 0 : 1
                source: shadowSource
                autoPaddingEnabled: true

                shadowEnabled: true
                shadowColor: card.shadowTone
                shadowOpacity: card.shadow * (card.blending ? 0.95 : 0.8)
                // The blur made to the card's size: left at one fixed amount the
                // shadow is soft round a small card and tight round a large one,
                // and looks different at every size.
                shadowBlur: card.blurShare(0.06)
                blurMax: 64
                shadowVerticalOffset: Math.round(card.height * 0.02)
            }

            // Blending: where the card touches the desktop, a tight, darker shadow
            // under the soft one, so it sits on the wallpaper rather than over it.
            MultiEffect {
                anchors.fill: parent

                visible: card.blending && card.shadow > 0 && !card.hardShadow && !card.frameless
                source: shadowSource
                autoPaddingEnabled: true

                shadowEnabled: true
                shadowColor: card.shadowTone
                shadowOpacity: 0.6
                shadowBlur: card.blurShare(0.02)
                blurMax: 64
                shadowVerticalOffset: Math.max(1, Math.round(card.height * 0.004))
            }
        }
    }

    // Blending, under a card with no frame: a pane of frosted glass made of
    // the wallpaper itself -- what is behind, blurred, greyed a little and
    // darkened in its own colour -- so the words read on any wallpaper and
    // the pane is plainly part of this desktop.
    Item {
        id: mica

        readonly property real margin: Math.round(card.height * 0.08)

        x: -margin
        y: -margin
        width: card.width + margin * 2
        height: card.height + margin * 2
        // Not under the folded newspaper, which lies on the desktop itself.
        visible: card.blending && card.frameless && card.look !== "fold"

        Item {
            id: micaCopy

            anchors.fill: parent
            visible: false

            Repeater {
                model: mica.visible ? card.behind : []

                ShaderEffectSource {
                    required property Item modelData

                    readonly property rect place: {
                        void (card.x + card.y + card.width + card.height);
                        const at = card.mapToItem(modelData, -mica.margin, -mica.margin);
                        return Qt.rect(at.x, at.y, mica.width, mica.height);
                    }

                    anchors.fill: parent
                    sourceItem: modelData
                    sourceRect: place
                    hideSource: false
                    live: true
                    smooth: true
                }
            }
        }

        Item {
            id: micaLook

            anchors.fill: parent
            visible: false
            layer.enabled: true

            MultiEffect {
                anchors.fill: parent
                source: micaCopy
                blurEnabled: true
                blur: card.blurShare(0.12)
                blurMax: 64
                saturation: -0.6
            }
            Rectangle {
                anchors.fill: parent
                color: Qt.hsla(card.wallHue, Math.min(0.35, card.wallSaturation), 0.12, 1)
                opacity: 0.62
            }
            // The light from above, on the top of the pane.
            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.07) }
                    GradientStop { position: 0.4; color: "transparent" }
                }
            }
        }

        Item {
            id: micaShape

            anchors.fill: parent
            visible: false
            layer.enabled: true

            Rectangle {
                anchors.fill: parent
                radius: Math.round(card.height * 0.09)
            }
        }

        // Its shadow: a soft dark copy of its shape in the wallpaper's own
        // darkest colour, a little below it.
        Item {
            id: micaShadowShape

            anchors.fill: parent

            Rectangle {
                anchors.fill: parent
                anchors.margins: mica.margin * 0.6
                radius: Math.round(card.height * 0.09)
                color: card.shadowTone
            }
        }
        // Drawn from a live copy, as the card's own shadow is, so it follows
        // the card's size.
        ShaderEffectSource {
            id: micaShadowSource

            anchors.fill: parent
            sourceItem: micaShadowShape
            hideSource: true
            live: true
            visible: false
        }
        MultiEffect {
            y: Math.round(card.height * 0.03)
            width: parent.width
            height: parent.height
            source: micaShadowSource
            blurEnabled: true
            blur: card.blurShare(0.08)
            blurMax: 64
            opacity: 0.7
        }
        MultiEffect {
            anchors.fill: parent
            source: micaLook
            maskEnabled: true
            maskSource: micaShape
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }

        // A hairline round it, lit at the top.
        Rectangle {
            anchors.fill: parent
            radius: Math.round(card.height * 0.09)
            color: "transparent"
            border.width: 1
            border.color: Qt.rgba(1, 1, 1, 0.14)
        }
    }

    Rectangle {
        visible: card.hardShadow && card.shadow > 0
        x: Math.round(card.width * 0.035 * card.shadow)
        y: x
        width: card.width
        height: card.height
        color: "#0b0b0b"
    }

    // --- the card, drawn once and then rounded --------------------------------

    Item {
        id: face

        // As large as the card and a margin round it when it is turned, so
        // that the edge of what is drawn is the card's own soft edge and not
        // the edge of the square it is drawn on.
        x: -card.bleed
        y: -card.bleed
        width: card.width + card.bleed * 2
        height: card.height + card.bleed * 2
        visible: false
        layer.enabled: true
        layer.smooth: true
        layer.mipmap: card.sharpScale > 1
        layer.textureSize: card.sharpSize

        Item {
            x: card.bleed
            y: card.bleed
            width: card.width
            height: card.height

            // ---- letter

            Item {
                anchors.fill: parent
                visible: card.look === "letter"

                Rectangle {
                    anchors.fill: parent
                    color: "#efe8d8"
                }

                // A little darker at the edges, the way old paper is.
                Rectangle {
                    anchors.fill: parent
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: Qt.rgba(0.4, 0.3, 0.15, 0.1) }
                        GradientStop { position: 0.15; color: "transparent" }
                        GradientStop { position: 0.85; color: "transparent" }
                        GradientStop { position: 1.0; color: Qt.rgba(0.4, 0.3, 0.15, 0.1) }
                    }
                }

                // The double border.
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: Math.round(card.width * 0.045)
                    color: "transparent"
                    border.width: Math.max(2, Math.round(card.width * 0.006))
                    border.color: "#3a2e28"
                }

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: Math.round(card.width * 0.045) + Math.max(5, Math.round(card.width * 0.014))
                    color: "transparent"
                    border.width: 1
                    border.color: "#3a2e28"
                }

                // The song's name at the head, and a rule under it.
                Text {
                    id: heading

                    x: card.wordsArea.x
                    width: card.wordsArea.width
                    y: card.height * 0.1
                    height: card.height * 0.09

                    text: card.title
                    color: "#241b15"
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.family: "Georgia"
                    font.pixelSize: Math.round(card.fontPx * 1.3)
                    font.weight: Font.Bold
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: heading.y + heading.height + card.height * 0.015
                    width: card.width * 0.28
                    height: 1
                    color: "#bab1a4"
                }

                // The singer's seal, in red, and their name beside it.
                Rectangle {
                    id: seal

                    readonly property real side: Math.round(card.width * 0.085)

                    x: card.width - card.width * 0.13 - seal.side
                    y: card.height - card.height * 0.1 - seal.side
                    width: seal.side
                    height: seal.side
                    radius: Math.max(2, Math.round(seal.side * 0.08))
                    color: "#8c2218"
                    visible: card.artist !== ""

                    Text {
                        anchors.centerIn: parent
                        text: card.artist.length > 0 ? card.artist.charAt(0).toUpperCase() : ""
                        color: "#efe8d8"
                        font.family: "Georgia"
                        font.pixelSize: Math.round(seal.side * 0.6)
                        font.weight: Font.Bold
                    }
                }

                Text {
                    anchors.right: seal.left
                    anchors.rightMargin: Math.round(card.width * 0.03)
                    anchors.verticalCenter: seal.verticalCenter
                    width: card.width * 0.55

                    text: card.artist
                    color: "#5a4e46"
                    elide: Text.ElideLeft
                    horizontalAlignment: Text.AlignRight
                    font.family: "Georgia"
                    font.italic: true
                    font.pixelSize: Math.round(card.fontPx * 0.75)
                }
            }

            // ---- the looks drawn in files of their own

            Loader {
                anchors.fill: parent

                readonly property var files: ({
                    vinyl: "CardVinyl.qml",
                    polaroid: "CardPolaroid.qml",
                    glass: "CardGlass.qml",
                    minimal: "CardMinimal.qml",
                    cd: "CardCd.qml",
                    ticket: "CardTicket.qml",
                    cinema: "CardCinema.qml",
                    cinemawide: "CardCinemaWide.qml",
                    cyber: "CardCyber.qml",
                    cybershard: "CardCyberShard.qml",
                    cybersign: "CardCyberSign.qml",
                    note: "CardNote.qml",
                    cassette: "CardCassette.qml",
                    receipt: "CardReceipt.qml",
                    booklet: "CardBooklet.qml",
                    aura: "CardAura.qml",
                    gradient: "CardGradient.qml",
                    led: "CardLed.qml",
                    terminal: "CardTerminal.qml",
                    pocket: "CardPocket.qml",
                    holo: "CardHolo.qml",
                    strip: "CardStrip.qml",
                    brutal: "CardBrutal.qml",
                    hifi: "CardHifi.qml",
                    newspaper: "CardNewspaper.qml",
                    tape: "CardTape.qml",
                    tapeclear: "CardTapeClear.qml",
                    tapepocket: "CardTapePocket.qml",
                    player: "CardPlayer.qml",
                    deck: "CardDeck.qml",
                    setlist: "CardSetlist.qml",
                    capsule: "CardCapsule.qml",
                    capsuleclassic: "CardCapsuleClassic.qml",
                    festival: "CardFestival.qml",
                    pass: "CardPass.qml",
                    swiss: "CardSwiss.qml",
                    float: "CardFloat.qml",
                    marquee: "CardMarquee.qml",
                    letterpress: "CardLetterpress.qml",
                    jukebox: "CardJukebox.qml",
                    zine: "CardZine.qml",
                    psych: "CardPsych.qml",
                    palette: "CardPalette.qml",
                    seven: "CardSeven.qml",
                    vu: "CardVu.qml",
                    sheet: "CardSheet.qml"
                })

                active: files[card.look] !== undefined
                source: active ? files[card.look] : ""
                onLoaded: item.card = card
            }

            // Blending: a pale card dimmed to the room it is in.
            Rectangle {
                anchors.fill: parent
                visible: card.gloom > 0 && !card.darkFace && !card.frameless
                color: card.shadowTone
                opacity: 0.3 * card.gloom
            }
            // The room's light on the card, from the top and
            // fading down, and a little shade gathering at its foot, the
            // way light falls on paper lying on a desk.
            Rectangle {
                anchors.fill: parent
                visible: card.blending && !card.frameless
                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: Qt.rgba(card.roomLight.r, card.roomLight.g, card.roomLight.b, card.lightTaken)
                    }
                    GradientStop { position: 0.5; color: "transparent" }
                    GradientStop { position: 1.0; color: Qt.rgba(card.shadowTone.r, card.shadowTone.g, card.shadowTone.b, 0.14) }
                }
            }
            // And the edge that faces the light, catching it.
            Rectangle {
                width: parent.width
                height: 1
                visible: card.blending && !card.frameless
                color: Qt.rgba(1, 1, 1, (card.darkFace ? 0.12 : 0.18) + 0.5 * card.wallLight * (card.darkFace ? 0.5 : 1))
            }
        }
    }

    Item {
        id: rounded

        x: -card.bleed
        y: -card.bleed
        width: card.width + card.bleed * 2
        height: card.height + card.bleed * 2
        visible: false
        layer.enabled: true
        layer.smooth: true
        layer.mipmap: card.sharpScale > 1
        layer.textureSize: card.sharpSize

        CardShape {
            x: card.bleed
            y: card.bleed
            width: card.width
            height: card.height
            look: card.look
            radius: card.corner
            tear: card.parts.tear
            notch: card.parts.notch
            cut: card.parts.cut
            drops: card.capsuleDrops
            neck: card.capsuleNeck
        }
    }

    MultiEffect {
        x: -card.bleed
        y: -card.bleed
        width: card.width + card.bleed * 2
        height: card.height + card.bleed * 2

        source: face
        maskEnabled: !card.frameless
        maskSource: rounded
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1.0
    }
}
