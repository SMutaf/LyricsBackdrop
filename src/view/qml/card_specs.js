.pragma library

// What each card is, in numbers: how wide against how tall, how much of the
// screen's height it takes, the type and ink the words are written in, and
// where in it they go. Read both by the card, which draws itself to these,
// and by the view, which places the card and the words before the card is
// even made -- one table, so the two cannot disagree.

var looks = ["vinyl", "glass", "polaroid", "letter", "minimal", "cd",
             "ticket", "cinema", "cyber", "cybershard", "cybersign", "note",
             "cassette", "receipt", "booklet", "aura", "led", "terminal",
             "pocket", "holo", "strip", "brutal", "hifi", "newspaper", "fold",
             "tape", "tapeclear", "tapepocket", "player", "deck", "setlist", "capsule",
             "festival", "pass", "swiss", "float", "marquee", "letterpress", "jukebox", "zine", "psych", "palette", "seven", "vu", "sheet"];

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
var styles = {
    // A record pulled out of its sleeve: a calm list with depth, the line
    // being sung sharp and the others falling out of focus.
    vinyl:    { aspect: 0.75, share: 1.0,  family: "",            weight: 600, align: "center",
                ink: "#f2f2f2", quiet: Qt.rgba(1, 1, 1, 0.62), around: 1, effect: "none",
                layout: "depth" },
    // A pane of glass beside the cover, the kind of widget that floats over
    // a desktop: the lines as a short list, the one being sung lit.
    glass:    { aspect: 2.0,  share: 0.62, family: "",            weight: 700, align: "left",
                ink: "#ffffff", quiet: Qt.rgba(1, 1, 1, 0.62), around: 1, effect: "none",
                layout: "list" },
    // An instant photo with its caption written by hand under it, as sung.
    polaroid: { aspect: 0.68, share: 1.0,  family: "Ink Free",    weight: 700, align: "center",
                ink: "#2b2b2b", quiet: "#6f6f6f", around: 1, effect: "none",
                layout: "typewriter", caret: false },
    // A letter on old paper: the lines one under another, read down the page.
    letter:   { aspect: 0.72, share: 1.0,  family: "Georgia",     weight: 400, align: "center",
                ink: "#241b15", quiet: "#7d6c58", around: 1, effect: "none",
                layout: "list" },
    // Swiss and plain: the line set as a block of type, a few words large.
    minimal:  { aspect: 0.78, share: 1.0,  family: "Segoe UI",    weight: 900, align: "left",
                ink: "#111111", quiet: "#9a9a9a", around: 1, effect: "none",
                layout: "composition" },
    // A jewel case: the words as its booklet prints them, a column.
    cd:       { aspect: 0.8,  share: 1.0,  family: "Bahnschrift", weight: 600, align: "left",
                ink: "#1c1c1e", quiet: "#8e8e93", around: 1, effect: "none",
                layout: "list" },
    // A ticket: the words printed under the song, a line either side.
    ticket:   { aspect: 2.6,  share: 0.5,  family: "Bahnschrift", weight: 600, align: "left",
                ink: "#2b2622", quiet: "#a39a8f", around: 1, effect: "none",
                layout: "list" },
    // A frame of film: subtitles at its foot.
    cinema:   { aspect: 1.85, share: 0.55, family: "Segoe UI",    weight: 700, align: "center",
                ink: "#ffd75e", quiet: Qt.rgba(1, 0.84, 0.37, 0.5), around: 0, effect: "outline",
                layout: "subtitle" },
    // Neon on near black: the line lit as a sign that strikes.
    // Three ways, chosen in the cyberpunk card's settings. A netrunner's
    // HUD panel: white words beside the hexagon.
    cyber:    { aspect: 1.53, share: 0.7,  family: "Bahnschrift", weight: 700, align: "left",
                ink: "#f2f6ff", quiet: Qt.rgba(0.55, 0.8, 0.88, 0.55), around: 1, effect: "none",
                layout: "neon" },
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
    // A board of amber lamps; the words are lit on its grid of dots, in a
    // pixel face whose every pixel is one lamp (see ledGrid). A board shows
    // one line at a time, fitted to its lamps.
    led:      { aspect: 2.5,  share: 0.62, family: "Jersey 10",   weight: 400, align: "center",
                ink: "#ffb33d", quiet: "#6a4314", around: 0, effect: "dots", fade: 0.8,
                spacing: 0, flat: true, layout: "list" },
    // A player in a terminal: the line typed out, the one before it above.
    terminal: { aspect: 1.05, share: 1.0,  family: "Consolas",    weight: 400, align: "left",
                ink: "#e6edf3", quiet: "#8b949e", around: 1, effect: "none", fade: 0.6,
                layout: "typewriter", caret: true },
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
    // A photo-booth strip, two inches by six: one line written under it.
    strip:    { aspect: 0.345, share: 1.0, family: "Ink Free",    weight: 700, align: "center",
                ink: "#262626", quiet: "#8c8c8c", around: 0, effect: "none", fade: 0.4, rows: 1,
                layout: "fade" },
    // Neo-brutalism: the line set as a poster, heavy, in capitals.
    brutal:   { aspect: 0.8,  share: 1.0,  family: "Segoe UI",    weight: 800, align: "left",
                ink: "#0b0b0b", quiet: Qt.rgba(0, 0, 0, 0.45), around: 1, effect: "none", fade: 0.7,
                layout: "poster" },
    // A stereo receiver's faceplate; the words lit in its tuning dial, which
    // has room above its scale for one line and a smaller one under it.
    hifi:     { aspect: 2.5,  share: 0.5,  family: "Bahnschrift", weight: 600, align: "center",
                ink: "#e9fbff", quiet: Qt.rgba(0.75, 0.93, 1, 0.38), around: 0, effect: "glow", fade: 0.2, rows: 1,
                layout: "spotlight" },
    // A front page: the line set as its pull-quote, a few words carrying it.
    newspaper:{ aspect: 0.7,  share: 1.0,  family: "Georgia",     weight: 400, align: "center",
                ink: "#1a1814", quiet: "#8a8170", around: 1, effect: "none", fade: 0.5,
                layout: "composition" },
    // A newspaper folded shut, picked up and opened again for every line,
    // the line its headline. No card round it: the sheet is the card, and
    // its own lyric layout draws it, paper and all.
    fold:     { aspect: 1.55, share: 0.72, family: "Abril Fatface", weight: 400, align: "center",
                ink: "#16130f", quiet: "#8a8170", around: 0, effect: "none", fade: 0, rows: 3,
                layout: "fold" },

    // Three of one family, each a piece of music hardware with the words made
    // the larger part of it: a tape's label, a pocket player's screen, and a
    // hi-fi deck's faceplate.
    //
    // The label written down, a line at a time, its counter counting them.
    // Three ways, chosen in the tape card's settings. A modern deck's
    // window: white words on dark glass.
    tape:     { aspect: 1.576, share: 0.68, family: "Segoe UI Variable Display", weight: 600, align: "left",
                ink: "#ffffff", quiet: Qt.rgba(1, 1, 1, 0.45), around: 1, effect: "none", fade: 1.4,
                layout: "list" },
    // A clear cassette: the words on its paper label.
    tapeclear: { aspect: 1.576, share: 0.68, family: "Segoe UI", weight: 600, align: "left",
                 ink: "#222222", quiet: "#8b867c", around: 1, effect: "none", fade: 1.4,
                 layout: "list" },
    // A pocket player: the words on its green screen.
    tapepocket: { aspect: 1.576, share: 0.68, family: "Space Mono", weight: 400, align: "left",
                  ink: "#d9ffe6", quiet: "#6f9f82", around: 1, effect: "none", fade: 1.2,
                  layout: "list", rows: 3 },
    // The screen with its ring round the line being sung: that line sharp,
    // the one before and the one after softer either side of it.
    player:   { aspect: 0.968, share: 0.85, family: "Segoe UI Variable Display", weight: 600, align: "left",
                ink: "#f4f5f7", quiet: "#a9aeb7", around: 1, effect: "none", fade: 1.4,
                layout: "depth" },
    // A deck's long display: two rows across it, taking turns.
    deck:     { aspect: 2.87,  share: 0.48, family: "Bahnschrift", weight: 300, align: "left",
                ink: "#f1e9d8", quiet: Qt.rgba(0.945, 0.914, 0.847, 0.66), around: 1, effect: "none", fade: 1.4, rows: 1,
                layout: "twoline" },

    // The sheet taped to a stage's floor: the words written down it in
    // marker, as a set's songs are, the one being sung the dark one.
    setlist:  { aspect: 0.72, share: 1.0,  family: "Caveat Brush", weight: 400, align: "left",
                ink: "#161514", quiet: "#6f6a62", around: 2, effect: "none", fade: 1.0,
                layout: "list" },
    // A desktop bar's music pill: one line at a time beside the turning
    // cover, in the system's own type.
    capsule:  { aspect: 4.615, share: 0.42, family: "",            weight: 600, align: "left",
                ink: "#f4f5f8", quiet: Qt.rgba(0.95, 0.96, 0.97, 0.5), around: 0, effect: "none", fade: 0.3, rows: 1,
                layout: "fade" },

    // Posters, passes and things of the stage, each drawn on a plate of its
    // own units: see Card<Name>.qml.
    // A festival's line-up poster: the line sung across the dark ground at its foot.
    festival: { aspect: 0.732, share: 1.0, family: "Playfair Display", weight: 400, align: "center",
                ink: "#f2e3c6", quiet: Qt.rgba(0.95, 0.89, 0.78, 0.5), around: 0, effect: "none", fade: 0.4,
                layout: "list" },
    // A laminated backstage pass: the words printed on it, a line either side.
    pass:     { aspect: 0.697, share: 1.0, family: "", weight: 600, align: "left",
                ink: "#111111", quiet: "#8a8a8a", around: 1, effect: "none", fade: 0.8,
                layout: "list" },
    // A Swiss concert poster: the line set as a block of heavy type at its foot.
    swiss:    { aspect: 0.732, share: 1.0, family: "", weight: 900, align: "left",
                ink: "#111111", quiet: "#9a958c", around: 1, effect: "none", fade: 0.5,
                layout: "composition" },
    // No card: the line large on the wallpaper itself, edged so it reads on any.
    float:    { aspect: 1.923, share: 0.7, family: "", weight: 900, align: "left",
                ink: "#ffffff", quiet: Qt.rgba(1, 1, 1, 0.55), around: 0, effect: "shadow", fade: 0.3,
                layout: "list" },
    // A theatre's marquee: the line put up in letters under the rule.
    marquee:  { aspect: 1.81, share: 0.62, family: "Oswald", weight: 700, align: "center",
                ink: "#111111", quiet: "#777777", around: 0, effect: "none", fade: 0.3,
                layout: "list" },
    // A hand-set show poster: the line between its double rules.
    letterpress:{ aspect: 0.707, share: 1.0, family: "Playfair Display", weight: 400, align: "center",
                ink: "#1c2a44", quiet: "#8a8270", around: 0, effect: "none", fade: 0.3,
                layout: "list" },
    // A jukebox's title strips: the line on the strip of the song playing.
    jukebox:  { aspect: 1.143, share: 0.7, family: "Oswald", weight: 700, align: "center",
                ink: "#222222", quiet: "#8a8a8a", around: 0, effect: "none", fade: 0.3,
                layout: "list" },
    // A photocopied fanzine: the words typed under the picture as they are sung.
    zine:     { aspect: 0.725, share: 1.0, family: "Special Elite", weight: 400, align: "left",
                ink: "#111111", quiet: "#6b6b6b", around: 1, effect: "none", fade: 0.6,
                layout: "typewriter", caret: false },
    // A sixties ballroom poster: the line on the rounded band at its foot.
    psych:    { aspect: 0.707, share: 1.0, family: "Shrikhand", weight: 400, align: "center",
                ink: "#ffd23f", quiet: Qt.rgba(1, 0.82, 0.25, 0.5), around: 0, effect: "none", fade: 0.3,
                layout: "list" },
    // A minimal album print: the line under the cover and its swatches.
    palette:  { aspect: 0.683, share: 1.0, family: "", weight: 600, align: "left",
                ink: "#111111", quiet: "#8a8a8a", around: 0, effect: "none", fade: 0.3,
                layout: "list" },
    // A single out of its sleeve, with no card round it: the line under them.
    seven:    { aspect: 1.3, share: 0.75, family: "", weight: 800, align: "center",
                ink: "#ffffff", quiet: Qt.rgba(1, 1, 1, 0.55), around: 0, effect: "shadow", fade: 0.3,
                layout: "list" },
    // A level meter: the line beside the cover under its face.
    vu:       { aspect: 1.435, share: 0.62, family: "", weight: 600, align: "left",
                ink: "#f3dfa6", quiet: Qt.rgba(0.95, 0.87, 0.65, 0.45), around: 0, effect: "none", fade: 0.3,
                layout: "list" },
    // An old sheet-music cover: the line under the bar of the tune.
    sheet:    { aspect: 0.707, share: 1.0, family: "Playfair Display", weight: 400, align: "center",
                ink: "#2d2418", quiet: "#8a7a5c", around: 0, effect: "none", fade: 0.3,
                layout: "list" }
};

function style(look) {
    return styles[look] !== undefined ? styles[look] : styles.vinyl;
}

// The LED board's grid of lamps, worked out from the face its words are set
// in. Jersey 10 is drawn on a grid of 1400/75 units to the pixel, so at a
// whole pixel size its pixels are exactly fontPx * 75 / 1400 across: that is
// the pitch of the lamps, and each of the face's pixels lights one lamp. The
// board is 68 lamps tall: two at the top, the name and the time in Micro 5
// (11 rows), the words (two lines of Jersey's 20) with room round them, the
// progress row, and two at the foot. The room makes the lamps, and so the
// words, small enough that a line of a song fits across the board.
function ledGrid(w, h) {
    var g = {};
    g.rows = 68;
    g.frame = Math.max(2, Math.round(h * 0.02));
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
    var px;
    switch (look) {
    case "glass":    px = h * 0.062; break;
    case "ticket":   px = h * 0.07; break;
    case "cinema":   px = h * 0.062; break;
    case "letter":   px = w * 0.055; break;
    case "polaroid": px = w * 0.05; break;
    case "minimal":  px = w * 0.066; break;
    case "cd":       px = w * 0.048; break;
    case "cyber":    px = h * 0.05; break;
    case "cybershard": px = h * 0.05; break;
    case "cybersign": px = h * 0.052; break;
    case "note":     px = w * 0.058; break;
    case "cassette": px = h * 0.052; break;
    case "receipt":  px = w * 0.05; break;
    case "booklet":  px = h * 0.048; break;
    case "aura":     px = w * 0.068; break;
    case "led":      px = h * 0.1; break;
    case "terminal": px = w * 0.04; break;
    case "pocket":   px = w * 0.05; break;
    case "holo":     px = w * 0.047; break;
    case "strip":    px = w * 0.064; break;
    case "brutal":   px = w * 0.06; break;
    case "hifi":     px = h * 0.064; break;
    case "newspaper": px = w * 0.05; break;
    case "fold":     px = h * 0.1; break;
    case "tape":     px = h * 0.058; break;
    case "tapeclear": px = h * 0.05; break;
    case "tapepocket": px = h * 0.034; break;
    case "player":   px = w * 0.052; break;
    case "deck":     px = h * 0.095; break;
    case "setlist":  px = w * 0.066; break;
    case "capsule":  px = h * 0.2; break;
    case "festival":  px = w * 0.05; break;
    case "pass":      px = w * 0.052; break;
    case "swiss":     px = w * 0.075; break;
    case "float":     px = h * 0.11; break;
    case "marquee":   px = h * 0.085; break;
    case "letterpress":px = w * 0.058; break;
    case "jukebox":   px = w * 0.042; break;
    case "zine":      px = w * 0.05; break;
    case "psych":     px = w * 0.048; break;
    case "palette":   px = w * 0.042; break;
    case "seven":     px = w * 0.042; break;
    case "vu":        px = h * 0.055; break;
    case "sheet":     px = w * 0.046; break;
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

    // The vinyl's sleeve: a square in the top half.
    p.artSide = Math.round(w * 0.5);
    p.artTop = Math.round(p.pad * 1.1);
    p.artLeft = Math.round(w * 0.12);

    // The polaroid's photograph, as wide as the frame allows.
    p.photoSide = Math.round(w - p.pad * 2);

    // The strip along the foot.
    p.footHeight = look === "polaroid" ? Math.round(p.font * 1.4) : Math.round(p.font * 2.9);

    // The minimal card: a frame and a ruled foot.
    p.inset = Math.round(w * 0.05);
    p.margin = Math.round(w * 0.12);
    p.minimalFoot = Math.round(w * 0.19);

    // The compact disc: the case's hinge, the cover and the disc beside it.
    p.hinge = Math.round(w * 0.06);
    p.cdLeft = Math.round(w * 0.135);
    p.cdTop = Math.round(w * 0.08);
    p.cdCover = Math.round(w * 0.56);
    p.cdDisc = Math.round(w * 0.5);
    p.cdFoot = Math.round(w * 0.16);

    // The ticket: the stub beyond the perforation, and the cover before it.
    p.tear = Math.round(w * 0.78);
    p.notch = Math.round(h * 0.07);
    p.ticketPad = Math.round(h * 0.1);
    p.ticketCover = Math.round(h - p.ticketPad * 2);
    p.ticketText = Math.round(p.ticketPad + p.ticketCover + h * 0.08);

    // The cinema: the black bars above and below the picture.
    p.bar = Math.round(h * 0.13);

    // The cyberpunk card: its cut corners and the frame inside them.
    p.cut = look === "cybershard" ? Math.round(h * 0.16)
          : look === "cyber" ? Math.round(h * 0.07) : Math.round(w * 0.08);
    p.frame = Math.round(w * 0.05);
    p.cyberHead = Math.round(w * 0.075);
    p.cyberTitle = Math.round(p.font * 1.55);
    p.cyberFoot = Math.round(w * 0.16);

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
    switch (look) {
    case "letter":
        return Qt.rect(w * 0.14, h * 0.24, w * 0.72, h * 0.5);
    case "glass":
        return Qt.rect(h * 0.95, h * 0.12, w - h * 1.07, h * 0.76);
    case "polaroid":
        top = p.pad + p.photoSide + p.pad * 0.6;
        return Qt.rect(p.pad, top, w - p.pad * 2, Math.max(1, h - top - p.footHeight - p.pad * 0.7));
    case "minimal":
        top = p.margin + w * 0.09;
        return Qt.rect(p.margin, top, w - p.margin * 2,
                       Math.max(1, h - top - p.margin - p.minimalFoot - w * 0.05));
    case "cd":
        top = p.cdTop + p.cdCover + w * 0.06;
        return Qt.rect(p.cdLeft, top, w * 0.73, Math.max(1, h - top - p.cdFoot - w * 0.04));
    case "ticket":
        top = h * 0.4;
        return Qt.rect(p.ticketText, top, p.tear - h * 0.08 - p.ticketText, h - top - p.ticketPad);
    case "cinema":
        // One line, like a subtitle: the box holds only the line being sung.
        return Qt.rect(w * 0.08, h * 0.6, w * 0.84, p.font * 2.7);
    // On each plate, in its units: see CardCyber, CardCyberShard and
    // CardCyberSign.
    case "cyber":
        return Qt.rect(w * 416 / 1040, h * 250 / 680, w * 580 / 1040, h * 240 / 680);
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
    case "led": {
        // On the lamps' grid: three lamps in from the sides, forty rows in
        // the middle of those between the name and the progress row.
        var top = 13 + Math.floor((p.ledRows - 17 - 40) / 2);
        return Qt.rect(p.ledPanelX + p.ledPitch * 3, p.ledPanelY + p.ledPitch * top,
                       (p.ledCols - 6) * p.ledPitch, 40 * p.ledPitch);
    }
    case "terminal":
        return Qt.rect(w * 0.07, h * 0.56, w * 0.86, h * 0.32);
    case "pocket": {
        // On its screen, under the cover's reflection: in millimetres of
        // the face's 61.8 across, from the screen's rows 136 to 200.
        var mm = w / 61.8;
        return Qt.rect(7.4 * mm, 29.2 * mm, 47 * mm, 10.2 * mm);
    }
    case "holo":
        return Qt.rect(w * 0.12, w * 0.86, w * 0.76, w * 0.36);
    case "strip":
        return Qt.rect(w * 0.1, w * 2.1, w * 0.8, w * 0.52);
    case "brutal":
        return Qt.rect(w * 0.07, w * 0.63, w * 0.86, w * 0.43);
    case "hifi":
        return Qt.rect(p.dialX + h * 0.06, p.dialY + h * 0.07, w * 0.56, h * 0.15);
    case "newspaper":
        return Qt.rect(w * 0.08, w * 1.0, w * 0.84, w * 0.3);
    // The whole of it: the sheet is drawn by the words' own layout.
    case "fold":
        return Qt.rect(0, 0, w, h);
    // On each plate, in its units: see CardTape, CardPlayer and CardDeck.
    case "tape":
        return Qt.rect(w * 60 / 1040, h * 424 / 660, w * 920 / 1040, h * 180 / 660);
    case "tapeclear":
        return Qt.rect(w * 88 / 1040, h * 126 / 660, w * 750 / 1040, h * 150 / 660);
    case "tapepocket":
        return Qt.rect(w * 696 / 1040, h * 200 / 660, w * 272 / 1040, h * 214 / 660);
    case "player":
        return Qt.rect(w * 52 / 600, h * 182 / 620, w * 496 / 600, h * 262 / 620);
    case "deck":
        return Qt.rect(w * 56 / 1320, h * 92 / 460, w * 880 / 1320, h * 224 / 460);
    // On the sheet and the pill, in their units: see CardSetlist and CardCapsule.
    case "setlist":
        return Qt.rect(w * 56 / 720, h * 335 / 1000, w * 608 / 720, h * 530 / 1000);
    case "capsule":
        return Qt.rect(w * 268 / 1200, h * 120 / 260, w * 702 / 1200, h * 110 / 260);
    case "festival":
        return Qt.rect(w * 30 / 600, h * 700 / 820, w * 540 / 600, h * 110 / 820);
    case "pass":
        return Qt.rect(w * 24 / 460, h * 392 / 660, w * 412 / 460, h * 150 / 660);
    case "swiss":
        return Qt.rect(w * 36 / 600, h * 600 / 820, w * 528 / 600, h * 190 / 820);
    case "float":
        return Qt.rect(w * 0 / 1000, h * 160 / 520, w * 1000 / 1000, h * 230 / 520);
    case "marquee":
        return Qt.rect(w * 60 / 760, h * 226 / 420, w * 640 / 760, h * 124 / 420);
    case "letterpress":
        return Qt.rect(w * 40 / 580, h * 522 / 820, w * 500 / 580, h * 164 / 820);
    case "jukebox":
        return Qt.rect(w * 130 / 640, h * 142 / 560, w * 476 / 640, h * 114 / 560);
    case "zine":
        return Qt.rect(w * 36 / 580, h * 500 / 800, w * 500 / 580, h * 190 / 800);
    case "psych":
        return Qt.rect(w * 64 / 580, h * 672 / 820, w * 452 / 580, h * 112 / 820);
    case "palette":
        return Qt.rect(w * 36 / 560, h * 744 / 820, w * 488 / 560, h * 66 / 820);
    case "seven":
        return Qt.rect(w * 10 / 780, h * 440 / 600, w * 760 / 780, h * 150 / 600);
    case "vu":
        return Qt.rect(w * 170 / 660, h * 308 / 460, w * 466 / 660, h * 88 / 460);
    case "sheet":
        return Qt.rect(w * 60 / 580, h * 636 / 820, w * 460 / 580, h * 130 / 820);
    default:
        top = p.artTop + p.artSide + p.pad * 0.7;
        return Qt.rect(p.pad, top, w - p.pad * 2, Math.max(1, h - top - p.footHeight - p.pad * 1.6));
    }
}
