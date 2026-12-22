.pragma library

// What each card is, in numbers: how wide against how tall, how much of the
// screen's height it takes, the type and ink the words are written in, and
// where in it they go. Read both by the card, which draws itself to these,
// and by the view, which places the card and the words before the card is
// even made -- one table, so the two cannot disagree.

var looks = ["vinyl", "glass", "polaroid", "letter", "minimal", "cd",
             "ticket", "cinema", "cinemawide", "cyber", "cybershard", "cybersign", "note",
             "cassette", "receipt", "booklet", "aura", "gradient", "led", "terminal",
             "pocket", "holo", "strip", "brutal", "hifi", "newspaper", "fold",
             "tape", "tapeclear", "tapepocket", "player", "deck", "setlist", "capsule", "capsuleclassic",
             "festival", "pass", "swiss", "float", "marquee", "letterpress", "jukebox", "zine", "psych", "palette", "seven", "vu", "sheet"];

// The system's own type, for the cards written plainly: Windows 11's, or the
// one before it, or whatever this desktop writes in.
var face = (function () {
    var here = Qt.fontFamilies();
    var wanted = ["Segoe UI Variable", "Segoe UI"];
    for (var i = 0; i < wanted.length; ++i) {
        if (here.indexOf(wanted[i]) >= 0) {
            return wanted[i];
        }
    }
    return Qt.application.font.family;
})();

// The face a terminal is written in: Windows 11's, or the one before it.
var mono = Qt.fontFamilies().indexOf("Cascadia Mono") >= 0 ? "Cascadia Mono" : "Consolas";

// A text in capitals. Turkish has two letters i, each with a capital of its
// own, and only the song can say which language its words are in: the desktop's
// has nothing to do with it.
function isTurkish(text) {
    return /[\u011f\u011e\u015f\u015e\u0131\u0130]/.test(text);
}
function capitals(text, turkish) {
    return (turkish ? text.replace(/i/g, "\u0130").replace(/\u0131/g, "I") : text).toUpperCase();
}

// The flat, loud colours a neo-brutalist card may be: the one nearest the
// cover's hue.
var flats = [["#ffd23f", 0.13], ["#ff8fab", 0.95], ["#7bf1a8", 0.4],
             ["#8ec5ff", 0.58], ["#ff9f45", 0.07], ["#c3a6ff", 0.73]];
function flatColour(colour) {
    if (colour.hslSaturation < 0.15 || colour.hslHue < 0) {
        return flats[0][0];
    }
    var best = flats[0][0];
    var nearest = 1;
    for (var i = 0; i < flats.length; ++i) {
        var apart = Math.abs(flats[i][1] - colour.hslHue);
        apart = Math.min(apart, 1 - apart);
        if (apart < nearest) {
            nearest = apart;
            best = flats[i][0];
        }
    }
    return best;
}

// Everything about a look that does not depend on its size.
//
//   aspect       width over height
//   share        how much of the chosen size it takes, so that a wide card
//                is about as big on the screen as a tall one
//   family       the type of the words; empty for the system's own
//   weight       how heavy
//   align        left, center or right
//   ink, quiet   the line being sung, and the lines either side of it
//   around       how many lines either side of it are shown
//   effect       an edge round the letters: none, shadow or outline; or
//                dots, for words lit on a board of lamps; or glow, for words
//                lit behind glass
//   fade         how far the words fade out at the room's top and foot, in
//                sizes of type; left out, as far as the look asks
//   layout       the lyric layout the card shows its words in. Every card has
//                one, and it is the card's, not a choice: it is the way the
//                thing the card is drawn from shows words -- a film shows
//                subtitles, a terminal types, a booklet is a column of text
//                -- so the lyric style chosen for the wallpaper is not used
//   caret        for a card whose words are typed: whether a caret is shown
//   rows         how many rows a line may wrap to; left out, two
//   small        how large the other lines are against the one being sung
//   above, below how many of them before it and after it, where those differ
//   soft         how far out of focus they are, from nought to one
//   quietAt      how strong they are, with the setting for it as it comes
//   tracking     room between the letters, in sizes of type
//   leading      how far apart a line's rows are, against the type's own
//   middle       whether the lines stand in the middle of their room, and not
//                from its top
//   plate        false for subtitles with no dark band under them
//
// The cards drawn on a plate of their own units say these three in them, and
// their aspect, their size of type and their room for the words come from it:
//
//   sheet        how large the plate is, across and down
//   type         the size of the line being sung, or the largest it may be
//   room         where on the plate the words go
//
// And what some of the layouts for cards ask besides:
//
//   turn         how crooked the card lies, in degrees; the words go with it
//   printed      how the words are printed: how far their edges wander, in
//                units, how worn they are, and how hard they were pressed
//   halos        light or shade round the line being sung: colour, how far, in
//                units, how far down, and how strong
//   loose        the words are not cut at their room's edge, for a halo's sake
//   writes       the line comes letter by letter, as it is written
//   lighter      the weight of the other lines, where it is not the first's
//   quietRows    how many rows one of the others may take
//   gap          between one row and the next, in units, for rows set apart
//   boxed        which row, from nought, is set in a block of the ink
//   step, grid   a board's: from one row to the next, and what everything on
//                it stands on, both in units
//   alone        the line is typed with none before it
var styles = {
    // A turntable from above, the words beside the record: the line being
    // sung large and sharp, the ones either side of it out of focus.
    vinyl:    { aspect: 1120 / 540, share: 0.86, family: face, weight: 650, align: "left",
                ink: "#eef2f5", quiet: "#eef2f5", around: 1, effect: "none", rows: 3,
                small: 0.69, soft: 0.34, quietAt: 0.6, spacing: 0.46, tracking: -0.012,
                layout: "lead" },
    // A slab of glass with the cover set into it: the line being sung large
    // beside it, the ones either side small.
    glass:    { aspect: 960 / 456, share: 0.84, family: face, weight: 650, align: "left",
                ink: "#ffffff", quiet: "#ffffff", around: 1, effect: "none", rows: 3,
                small: 0.65, quietAt: 0.72, spacing: 0.4, tracking: -0.012,
                layout: "lead" },
    // An instant photo with its caption written by hand under it, as sung.
    polaroid: { sheet: [640, 868], type: 40, room: [36, 627, 568, 180],
                share: 1.0, family: "Ink Free", weight: 700, align: "center",
                ink: "#23232b", quiet: "#23232b", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.7, quietAt: 0.7, spacing: 0.24, leading: 0.94, quietRows: 2, writes: true,
                layout: "lead" },
    // A letter on old paper: the lines one under another, read down the page.
    letter:   { aspect: 0.72, share: 1.0,  family: "Georgia",     weight: 400, align: "center",
                ink: "#241b15", quiet: "#7d6c58", around: 1, effect: "none",
                layout: "list" },
    // Swiss and plain: the line set as a block of heavy type, and the next one
    // going on from it in grey.
    minimal:  { sheet: [680, 900], type: 71, room: [78, 76, 524, 630],
                share: 1.0, family: "Segoe UI", weight: 900, align: "left",
                ink: "#101010", quiet: "#101010", around: 1, above: 0, effect: "none", rows: 5,
                small: 1, quietAt: 0.49, spacing: 0.05, tracking: -0.042, leading: 0.77, quietRows: 4,
                layout: "lead" },
    // A jewel case: the words as its booklet prints them, a column.
    cd:       { aspect: 0.8,  share: 1.0,  family: "Bahnschrift", weight: 600, align: "left",
                ink: "#1c1c1e", quiet: "#8e8e93", around: 1, effect: "none",
                layout: "list" },
    // A ticket: the words printed under the song, the next line smaller.
    ticket:   { sheet: [1180, 430], type: 42, room: [438, 142, 420, 250],
                share: 0.52, family: "Bahnschrift", weight: 600, align: "left",
                ink: "#2a2420", quiet: "#2a2420", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.6, quietAt: 0.68, spacing: 0.4, tracking: -0.01, leading: 1.1, quietRows: 2,
                layout: "lead" },
    // A frame of film: subtitles at its foot.
    cinema:   { aspect: 1.85, share: 0.55, family: "Segoe UI",    weight: 700, align: "center",
                ink: "#ffd75e", quiet: Qt.rgba(1, 0.84, 0.37, 0.5), around: 0, effect: "outline",
                layout: "subtitle" },
    // The wide one, chosen in the cinema card's settings: a whole frame of
    // film, its subtitles on the picture with no band under them.
    cinemawide: { aspect: 1160 / 486, share: 0.75, family: face, weight: 650, align: "center",
                  ink: "#fff4dc", quiet: Qt.rgba(1, 0.96, 0.86, 0.5), around: 0, effect: "none", plate: false,
                  layout: "subtitle" },
    // Neon on near black: the line lit as a sign that strikes.
    // Three ways, chosen in the cyberpunk card's settings. A netrunner's
    // HUD panel: white words lit in cyan beside the hexagon.
    cyber:    { sheet: [1180, 660], type: 52, room: [420, 212, 710, 246],
                share: 0.68, family: "Bahnschrift", weight: 700, align: "left",
                ink: "#f4fbff", quiet: "#7fd6e6", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.56, quietAt: 0.94, spacing: 0.36, tracking: -0.012, leading: 1.06, lighter: 600, quietRows: 2,
                halos: [["#00cdff", 7, 0, 0.75], ["#0096ff", 26, 0, 0.8]], loose: true,
                layout: "lead" },
    // A data shard: pale words on the black chip.
    cybershard: { aspect: 1.53, share: 0.7, family: "Segoe UI", weight: 700, align: "left",
                  ink: "#f2ffe0", quiet: "#6d7a5e", around: 1, effect: "none",
                  layout: "list" },
    // A neon sign: white words with a blue glow under it.
    cybersign: { aspect: 1.53, share: 0.7, family: "Segoe UI", weight: 600, align: "left",
                 ink: "#ffffff", quiet: "#6c6888", around: 1, effect: "none",
                 layout: "neon" },
    // A sticky note: the words written on it in pen as they are sung.
    note:     { aspect: 0.92, share: 1.0,  family: "Ink Free",    weight: 700, align: "left",
                ink: "#1f3a8a", quiet: "#7f8fb8", around: 1, effect: "none",
                layout: "typewriter", caret: false },

    // A compact cassette, 100.4 by 63.8 mm: the words written on its label,
    // which has room for one line.
    cassette: { aspect: 1.565, share: 0.62, family: "Ink Free",   weight: 700, align: "center",
                ink: "#1d2a5a", quiet: "#8790ad", around: 0, effect: "none", fade: 0.4,
                layout: "single" },
    // A till roll, 80 mm wide, printed in the thermal printer's one grey:
    // each line printed and the paper fed up past it.
    receipt:  { aspect: 0.46, share: 1.0,  family: "Consolas",    weight: 400, align: "left",
                ink: "#1b1b1b", quiet: "#8d8c87", around: 1, effect: "none", fade: 0.8,
                layout: "list" },
    // A CD booklet opened flat: two 120 mm pages, the cover and the words,
    // set as a column with the line being sung picked out.
    booklet:  { aspect: 2.0,  share: 0.6,  family: "Georgia",     weight: 400, align: "left",
                ink: "#1f1b16", quiet: "#a39a8d", around: 2, effect: "none", fade: 1.0,
                layout: "list" },
    // The cover's colours melted: the lines in depth, the one being sung
    // sharp and the others gone soft like the colours behind them.
    aura:     { aspect: 0.82, share: 1.0,  family: "Segoe UI",    weight: 800, align: "left",
                ink: "#ffffff", quiet: Qt.rgba(1, 1, 1, 0.4), around: 1, effect: "none", fade: 0.8,
                layout: "depth" },
    // The cover's colours as one soft field and nothing on it but the words,
    // as large as they will go.
    gradient: { aspect: 620 / 660, share: 1.0, family: face, weight: 650, align: "left",
                ink: "#ffffff", quiet: "#ffffff", around: 1, effect: "none", rows: 3,
                small: 0.74, quietAt: 0.8, spacing: 0.44, tracking: -0.014,
                layout: "lead" },
    // A board of amber lamps; the words are lit on its grid of dots, in a
    // pixel face whose every pixel is one lamp (see ledGrid). It keeps its
    // size, and a long line takes a third row.
    led:      { aspect: 1300 / 540, share: 0.62, family: "Jersey 10",   weight: 400, align: "center",
                ink: "#ffbb42", quiet: "#6a4314", around: 0, effect: "dots", fade: 0,
                spacing: 0, flat: true, rows: 3, layout: "board" },
    // A player in a terminal: the line typed out on its own row, the ones
    // before and after it in rows of theirs.
    terminal: { sheet: [1080, 800], type: 39, room: [131, 484, 884, 124],
                share: 0.82, family: mono, weight: 600, align: "left",
                ink: "#e6edf3", quiet: "#8b949e", around: 0, effect: "none", fade: 0, rows: 2,
                tracking: -0.02, leading: 1.0, alone: true, layout: "typewriter", caret: true },
    // A pocket player, about 62 by 104 mm, the words on its little screen,
    // the way such players showed a song's words: the line filling in as it
    // is sung, the next one under it.
    pocket:   { aspect: 0.597, share: 1.0, family: "Arial",       weight: 700, align: "left",
                ink: "#111111", quiet: "#8a8a8a", around: 0, effect: "none", fade: 0.5,
                layout: "karaoke" },
    // A trading card, 63 by 88 mm: the words its flavour text, one line at
    // a time.
    holo:     { aspect: 0.716, share: 1.0, family: "Georgia",     weight: 400, align: "center",
                ink: "#22190f", quiet: "#857862", around: 1, effect: "none", fade: 0.6,
                layout: "fade" },
    // A photo-booth strip: the line written by hand under it.
    strip:    { sheet: [430, 900], type: 39, room: [20, 684, 390, 198], turn: 1.7,
                share: 1.0, family: "Ink Free", weight: 700, align: "center",
                ink: "#222226", quiet: "#222226", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.69, quietAt: 0.7, spacing: 0.3, leading: 0.9, quietRows: 2, writes: true,
                layout: "lead" },
    // Neo-brutalism: the line set in capitals, every row as wide as the card
    // and one of them in a block of black.
    brutal:   { sheet: [702, 882], type: 128, room: [36, 368, 632, 326],
                share: 1.0, family: "Archivo Black", weight: 400, align: "left",
                ink: "#0b0b0b", quiet: "#0b0b0b", around: 0, effect: "none", fade: 0, rows: 5,
                tracking: -0.04, leading: 0.9, gap: 9, boxed: 1, capitals: true,
                layout: "set" },
    // A stereo receiver's faceplate; the words lit in its tuning dial, which
    // has room above its scale for one line and a smaller one under it.
    hifi:     { aspect: 2.5,  share: 0.5,  family: "Bahnschrift", weight: 600, align: "center",
                ink: "#e9fbff", quiet: Qt.rgba(0.75, 0.93, 1, 0.38), around: 0, effect: "glow", fade: 0.2, rows: 1,
                layout: "spotlight" },
    // A front page: the line is its headline.
    newspaper:{ sheet: [690, 930], type: 61, room: [30, 166, 630, 212],
                share: 1.0, family: "Georgia", weight: 700, align: "center",
                ink: "#1b1813", quiet: "#6d6455", around: 0, effect: "none", fade: 0, rows: 3,
                tracking: -0.032, leading: 0.91, middle: true, printed: [0.9, 1, 0],
                layout: "lead" },
    // A newspaper folded shut, picked up and opened again for every line,
    // the line its headline. No card round it: the sheet is the card, and
    // its own lyric layout draws it, paper and all.
    fold:     { aspect: 900 / 580, share: 0.8, family: "Abril Fatface", weight: 400, align: "center",
                ink: "#17130e", quiet: "#4c443a", around: 0, effect: "none", fade: 0, rows: 3,
                layout: "fold" },

    // Three of one family, each a piece of music hardware with the words made
    // the larger part of it: a tape's label, a pocket player's screen, and a
    // hi-fi deck's faceplate.
    //
    // The label written down, a line at a time, its counter counting them.
    // Three ways, chosen in the tape card's settings. A cassette in the
    // cover's own colours, its reels in the window over the words.
    tape:     { sheet: [1100, 720], type: 54, room: [62, 402, 976, 250],
                share: 0.7, family: face, weight: 700, align: "left",
                ink: "#ffffff", quiet: "#ffffff", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.575, quietAt: 0.76, spacing: 0.28, tracking: -0.026, leading: 0.82, lighter: 600, quietRows: 2,
                layout: "lead" },
    // A clear cassette: the words on its paper label.
    tapeclear: { aspect: 1.576, share: 0.68, family: "Segoe UI", weight: 600, align: "left",
                 ink: "#222222", quiet: "#8b867c", around: 1, effect: "none", fade: 1.4,
                 layout: "list" },
    // A pocket player: the words on its green screen.
    tapepocket: { aspect: 1.576, share: 0.68, family: "Space Mono", weight: 400, align: "left",
                  ink: "#d9ffe6", quiet: "#6f9f82", around: 1, effect: "none", fade: 1.2,
                  layout: "list", rows: 3 },
    // The cover melting into its own dark tone: the line being sung large
    // over it, and the next one under.
    player:   { aspect: 520 / 760, share: 1.0, family: face, weight: 650, align: "left",
                ink: "#ffffff", quiet: "#ffffff", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.61, quietAt: 0.66, spacing: 0.42, tracking: -0.012,
                layout: "lead" },
    // A deck's long display: two rows across it, taking turns.
    deck:     { aspect: 2.87,  share: 0.48, family: "Bahnschrift", weight: 300, align: "left",
                ink: "#f1e9d8", quiet: Qt.rgba(0.945, 0.914, 0.847, 0.66), around: 1, effect: "none", fade: 1.4, rows: 1,
                layout: "twoline" },

    // The sheet taped to a stage's floor: the words written down it in
    // marker, as a set's songs are, the one being sung the dark one.
    setlist:  { aspect: 0.72, share: 1.0,  family: "Caveat Brush", weight: 400, align: "left",
                ink: "#161514", quiet: "#6f6a62", around: 2, effect: "none", fade: 1.0,
                layout: "list" },
    // Two drops of glass run into one: one line at a time beside the turning
    // cover, in the system's own type.
    capsule:  { aspect: 1080 / 168, share: 0.28, family: face, weight: 650, align: "left",
                ink: "#ffffff", quiet: Qt.rgba(1, 1, 1, 0.5), around: 0, effect: "none", fade: 0.3, rows: 1,
                layout: "fade" },

    // Or a desktop bar's flat pill, taller, with the name over the line.
    capsuleclassic: { aspect: 4.615, share: 0.42, family: "", weight: 600, align: "left",
                ink: "#f4f5f8", quiet: Qt.rgba(0.95, 0.96, 0.97, 0.5), around: 0, effect: "none", fade: 0.3, rows: 1,
                layout: "fade" },

    // A festival's poster at dusk: the line the headliner, its rows as wide as
    // the bill, and the lines round it under it.
    festival: { sheet: [660, 920], type: 88, room: [30, 144, 600, 356],
                share: 1.0, family: "Bungee", weight: 400, align: "center",
                ink: "#fff0d2", quiet: "#ff8a76", around: 0, effect: "none", fade: 0, rows: 5,
                leading: 0.98, gap: 3, printed: [0.8, 0.9, 0],
                layout: "set" },
    // A laminated backstage pass: the words printed on it, a line either side.
    pass:     { aspect: 0.697, share: 1.0, family: "", weight: 600, align: "left",
                ink: "#111111", quiet: "#8a8a8a", around: 1, effect: "none", fade: 0.8,
                layout: "list" },
    // A Swiss concert poster: the line a block of heavy type at its foot, the
    // next one going on from it in grey.
    swiss:    { sheet: [660, 920], type: 57, room: [38, 656, 590, 250],
                share: 1.0, family: "Segoe UI", weight: 900, align: "left",
                ink: "#111111", quiet: "#111111", around: 1, above: 0, effect: "none", rows: 3,
                small: 1, quietAt: 0.5, spacing: 0.04, tracking: -0.045, leading: 0.74, quietRows: 2,
                layout: "lead" },
    // No card: the line large on the wallpaper itself, which goes soft and
    // deep behind it.
    float:    { sheet: [1280, 560], type: 78, room: [0, 168, 1264, 286],
                share: 0.72, family: face, weight: 800, align: "left",
                ink: "#ffffff", quiet: "#ffffff", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.54, quietAt: 0.82, spacing: 0.24, tracking: -0.032, leading: 0.79, lighter: 650, quietRows: 2,
                halos: [["#00081e", 18, 2, 0.4]], loose: true,
                layout: "lead" },
    // A theatre's marquee: the line put up in letters on its lit board, each
    // row standing on its rail.
    marquee:  { sheet: [1240, 720], type: 81, room: [98, 220, 1044, 226],
                share: 0.66, family: "Oswald", weight: 700, align: "center",
                ink: "#16110d", quiet: "#c4271f", around: 0, effect: "none", fade: 0, rows: 2,
                step: 113, tracking: 0.012, capitals: true,
                layout: "board" },
    // A hand-set show poster: the line between its double rules, every row as
    // wide as the forme.
    letterpress:{ sheet: [660, 920], type: 150, room: [40, 238, 580, 494],
                share: 1.0, family: "Abril Fatface", weight: 400, align: "center",
                ink: "#1b2a47", quiet: "#cc3a30", around: 0, effect: "none", fade: 0, rows: 6,
                leading: 0.98, gap: 9, printed: [0.9, 1, 1],
                layout: "set" },
    // A jukebox's title strips: the line on the strip of the song playing, the
    // ones round it on the strips over and under.
    jukebox:  { sheet: [980, 820], type: 58, room: [186, 210, 720, 156],
                share: 0.76, family: "Oswald", weight: 700, align: "center",
                ink: "#1d1a18", quiet: "#5c554d", around: 0, effect: "none", fade: 0, rows: 2,
                leading: 0.83, tracking: -0.005, middle: true,
                layout: "lead" },
    // A photocopied fanzine: the line typed out, cut into strips and pasted
    // down, white on black.
    zine:     { sheet: [680, 900], type: 42, room: [24, 562, 640, 204], turn: 1.6,
                share: 1.0, family: "Special Elite", weight: 400, align: "left",
                ink: "#f3f1ea", quiet: "#4b4a48", around: 0, effect: "none", fade: 0, rows: 3,
                layout: "strips" },
    // A sixties ballroom poster: the line in the pool of ink at its foot.
    psych:    { aspect: 600 / 840, share: 1.0, family: "Shrikhand", weight: 400, align: "center",
                ink: "#ffe6bd", quiet: "#ffe6bd", around: 0, effect: "none", middle: true, leading: 0.84, rows: 3,
                layout: "lead" },
    // A minimal album print: the line under the cover and its swatches.
    palette:  { sheet: [660, 920], type: 45, room: [36, 704, 588, 186],
                share: 1.0, family: face, weight: 700, align: "left",
                ink: "#111111", quiet: "#111111", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.62, quietAt: 0.6, spacing: 0.36, tracking: -0.028, leading: 0.83, lighter: 500, quietRows: 2,
                layout: "lead" },
    // A single out of its sleeve, with no card round it: the line under them.
    seven:    { sheet: [1120, 760], type: 49, room: [0, 562, 1120, 198],
                share: 0.76, family: face, weight: 750, align: "left",
                ink: "#ffffff", quiet: "#ffffff", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.65, quietAt: 0.82, spacing: 0.26, tracking: -0.028, leading: 0.82, lighter: 600, quietRows: 2,
                halos: [["#00081e", 16, 2, 0.45]], loose: true,
                layout: "lead" },
    // A level meter: the line beside the cover under its face.
    vu:       { aspect: 1.435, share: 0.62, family: "", weight: 600, align: "left",
                ink: "#f3dfa6", quiet: Qt.rgba(0.95, 0.87, 0.65, 0.45), around: 0, effect: "none", fade: 0.3,
                layout: "list" },
    // An old sheet-music cover: the line under the bar of the tune.
    sheet:    { sheet: [660, 920], type: 45, room: [58, 632, 544, 238],
                share: 1.0, family: "Playfair Display", weight: 500, align: "center",
                ink: "#2b2013", quiet: "#2b2013", around: 1, above: 0, effect: "none", rows: 3,
                small: 0.645, quietAt: 0.7, spacing: 0.4, tracking: -0.008, leading: 0.87, quietRows: 2, printed: [0.8, 0.9, 0],
                layout: "lead" }
};

for (var each in styles) {
    if (styles[each].sheet !== undefined) {
        styles[each].aspect = styles[each].sheet[0] / styles[each].sheet[1];
    }
}

function style(look) {
    return styles[look] !== undefined ? styles[look] : styles.vinyl;
}

// The LED board's grid of lamps, worked out from the face its words are set
// in. Jersey 10 is drawn on a grid of 1400/75 units to the pixel, so at a
// whole pixel size its pixels are exactly fontPx * 75 / 1400 across: that is
// the pitch of the lamps, and each of the face's pixels lights one lamp. The
// board is 83 lamps tall: the name and the time near its top, the words in the
// middle, sixteen lamps to a row and up to three of them, the next line under
// them in letters seven lamps tall, and the progress row at its foot.
function ledGrid(w, h) {
    var g = {};
    g.rows = 83;
    g.frame = Math.max(2, Math.round(h * 0.037));
    g.font = Math.max(19, Math.round((h - g.frame * 2) / g.rows * 1400 / 75));
    g.pitch = g.font * 75 / 1400;
    g.cols = Math.floor((w - g.frame * 2) / g.pitch);
    g.x = (w - g.cols * g.pitch) / 2;
    g.y = (h - g.rows * g.pitch) / 2;
    return g;
}

// How big the words are written, for a card this size.
function fontPx(look, w, h) {
    if (look === "led") {
        return ledGrid(w, h).font;
    }
    if (style(look).type !== undefined) {
        return Math.max(9, Math.round(style(look).type * w / style(look).sheet[0]));
    }
    var px;
    switch (look) {
    case "vinyl":    px = h * 36 / 540; break;
    case "glass":    px = h * 38 / 456; break;
    case "cinema":   px = h * 0.062; break;
    case "cinemawide": px = h * 40 / 486; break;
    case "letter":   px = w * 0.055; break;
    case "cd":       px = w * 0.048; break;
    case "cybershard": px = h * 0.05; break;
    case "cybersign": px = h * 0.052; break;
    case "note":     px = w * 0.058; break;
    case "cassette": px = h * 0.052; break;
    case "receipt":  px = w * 0.05; break;
    case "booklet":  px = h * 0.048; break;
    case "aura":     px = w * 0.068; break;
    case "gradient": px = w * 46 / 620; break;
    case "pocket":   px = w * 0.05; break;
    case "holo":     px = w * 0.047; break;
    case "hifi":     px = h * 0.064; break;
    case "tapeclear": px = h * 0.05; break;
    case "tapepocket": px = h * 0.034; break;
    case "player":   px = w * 38 / 520; break;
    case "deck":     px = h * 0.095; break;
    case "setlist":  px = w * 0.066; break;
    case "capsule":  px = h * 30 / 168; break;
    case "capsuleclassic": px = h * 0.2; break;
    case "pass":      px = w * 0.052; break;
    case "psych":     px = w * 35 / 600; break;
    case "vu":        px = h * 0.055; break;
    default:         px = w * 0.048; break;
    }
    return Math.max(9, Math.round(px));
}

// The measured parts of the looks that have them, which the drawing and the
// room left for the words both come from.
function parts(look, w, h) {
    var p = {};
    p.pad = Math.round(w * 0.075);
    p.font = fontPx(look, w, h);

    // The compact disc: the case's hinge, the cover and the disc beside it.
    p.hinge = Math.round(w * 0.06);
    p.cdLeft = Math.round(w * 0.135);
    p.cdTop = Math.round(w * 0.08);
    p.cdCover = Math.round(w * 0.56);
    p.cdDisc = Math.round(w * 0.5);
    p.cdFoot = Math.round(w * 0.16);

    // The ticket: where it tears, and the bites at either end of that.
    p.tear = Math.round(w * 884 / 1180);
    p.notch = Math.round(w * 21 / 1180);

    // The cinema: the black bars above and below the picture.
    p.bar = Math.round(h * 0.13);

    // The cyberpunk card: its cut corners and the frame inside them.
    p.cut = look === "cybershard" ? Math.round(h * 0.16)
          : look === "cyber" ? w * 68 / 1180 : Math.round(w * 0.08);
    p.frame = Math.round(w * 0.05);

    // The sticky note: the photo pinned at the top.
    p.notePad = Math.round(w * 0.09);
    p.notePhoto = Math.round(w * 0.3);

    // The cassette, in millimetres of its 100.4 across.
    p.mm = w / 100.4;

    // The LED board: its panel and the pitch of its lamps, whole pixels so
    // that the words' lamps and the panel's fall on one grid.
    var grid = ledGrid(w, h);
    p.ledPitch = grid.pitch;
    p.ledPanelX = grid.x;
    p.ledPanelY = grid.y;
    p.ledCols = grid.cols;
    p.ledRows = grid.rows;
    p.ledFrame = grid.frame;

    // The receiver: its walnut cheeks and its tuning dial.
    p.cheek = Math.round(h * 0.09);
    p.dialX = Math.round(p.cheek + h * 0.07);
    p.dialY = Math.round(h * 0.09);
    p.dialW = Math.round(w - p.dialX * 2);
    p.dialH = Math.round(h * 0.42);

    return p;
}

// Where in a card this size the words go.
function wordsArea(look, w, h) {
    var p = parts(look, w, h);
    var top;
    if (style(look).room !== undefined) {
        var unit = w / style(look).sheet[0];
        var room = style(look).room;
        return Qt.rect(Math.round(room[0] * unit), Math.round(room[1] * unit),
                       Math.round(room[2] * unit), Math.round(room[3] * unit));
    }
    switch (look) {
    case "letter":
        return Qt.rect(w * 0.14, h * 0.24, w * 0.72, h * 0.5);
    // In each one's own units: see CardVinyl, CardGlass and CardGradient.
    case "vinyl":
        return Qt.rect(w * 664 / 1120, h * 184 / 540, w * 412 / 1120, h * 316 / 540);
    case "glass":
        return Qt.rect(w * 480 / 960, h * 116 / 456, w * 446 / 960, h * 264 / 456);
    case "gradient":
        return Qt.rect(w * 52 / 620, h * 186 / 660, w * 526 / 620, h * 430 / 660);
    case "cd":
        top = p.cdTop + p.cdCover + w * 0.06;
        return Qt.rect(p.cdLeft, top, w * 0.73, Math.max(1, h - top - p.cdFoot - w * 0.04));
    case "cinema":
        // One line, like a subtitle: the box holds only the line being sung.
        return Qt.rect(w * 0.08, h * 0.6, w * 0.84, p.font * 2.7);
    // Two rows, over the song and its singer: see CardCinemaWide.
    case "cinemawide":
        return Qt.rect(w * 0.1, h * 288 / 486, w * 0.8, h * 146 / 486);
    // On each plate, in its units: see CardCyber, CardCyberShard and
    // CardCyberSign.
    case "cybershard":
        return Qt.rect(w * 140 / 1040, h * 430 / 680, w * 800 / 1040, h * 160 / 680);
    case "cybersign":
        return Qt.rect(w * 56 / 1040, h * 466 / 680, w * 920 / 1040, h * 180 / 680);
    case "note":
        top = p.notePad + p.notePhoto + w * 0.08;
        return Qt.rect(p.notePad, top, w - p.notePad * 2, Math.max(1, h - top - p.notePad * 1.2));
    case "cassette":
        return Qt.rect(w * 0.08, h * 0.176, w * 0.84, h * 0.142);
    case "receipt":
        return Qt.rect(w * 0.08, w * 0.9, w * 0.84, w * 0.55);
    case "booklet":
        return Qt.rect(h * 1.1, h * 0.31, w - h * 1.2, h * 0.56);
    case "aura":
        return Qt.rect(w * 0.08, h * 0.3, w * 0.84, h * 0.58);
    case "led":
        // On the lamps' grid: eight lamps in from the sides, forty-eight rows
        // between the name and the next line.
        return Qt.rect(p.ledPanelX + p.ledPitch * 8, p.ledPanelY + p.ledPitch * 14,
                       (p.ledCols - 16) * p.ledPitch, 48 * p.ledPitch);
    case "pocket": {
        // On its screen, under the cover's reflection: in millimetres of
        // the face's 61.8 across, from the screen's rows 136 to 200.
        var mm = w / 61.8;
        return Qt.rect(7.4 * mm, 29.2 * mm, 47 * mm, 10.2 * mm);
    }
    case "holo":
        return Qt.rect(w * 0.12, w * 0.86, w * 0.76, w * 0.36);
    case "hifi":
        return Qt.rect(p.dialX + h * 0.06, p.dialY + h * 0.07, w * 0.56, h * 0.15);
    case "fold":
        return Qt.rect(0, 0, w, h);
    // On each plate, in its units: see CardTape, CardPlayer and CardDeck.
    case "tapeclear":
        return Qt.rect(w * 88 / 1040, h * 126 / 660, w * 750 / 1040, h * 150 / 660);
    case "tapepocket":
        return Qt.rect(w * 696 / 1040, h * 200 / 660, w * 272 / 1040, h * 214 / 660);
    case "player":
        return Qt.rect(w * 40 / 520, h * 396 / 760, w * 440 / 520, h * 240 / 760);
    case "deck":
        return Qt.rect(w * 56 / 1320, h * 92 / 460, w * 880 / 1320, h * 224 / 460);
    // On the sheet and the pill, in their units: see CardSetlist and CardCapsule.
    case "setlist":
        return Qt.rect(w * 56 / 720, h * 335 / 1000, w * 608 / 720, h * 530 / 1000);
    case "capsule":
        return Qt.rect(w * 236 / 1080, h * 74 / 168, w * 690 / 1080, h * 46 / 168);
    case "capsuleclassic":
        return Qt.rect(w * 268 / 1200, h * 120 / 260, w * 702 / 1200, h * 110 / 260);
    case "pass":
        return Qt.rect(w * 24 / 460, h * 392 / 660, w * 412 / 460, h * 150 / 660);
    case "psych":
        return Qt.rect(w * 48 / 600, h * 640 / 840, w * 504 / 600, h * 138 / 840);
    case "vu":
        return Qt.rect(w * 170 / 660, h * 308 / 460, w * 466 / 660, h * 88 / 460);
    default:
        return Qt.rect(p.pad, p.pad, w - p.pad * 2, Math.max(1, h - p.pad * 2));
    }
}
