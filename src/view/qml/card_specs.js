.pragma library

// What each card is, in numbers: how wide against how tall, how much of the
// screen's height it takes, the type and ink the words are written in, and
// where in it they go. Read both by the card, which draws itself to these,
// and by the view, which places the card and the words before the card is
// even made -- one table, so the two cannot disagree.

var looks = ["vinyl", "glass", "polaroid", "letter", "minimal", "cd",
             "ticket", "cinema", "cyber", "note"];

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
//   effect       an edge round the letters: none, shadow or outline
var styles = {
    vinyl:    { aspect: 0.75, share: 1.0,  family: "",            weight: 600, align: "center",
                ink: "#f2f2f2", quiet: Qt.rgba(1, 1, 1, 0.62), around: 1, effect: "none" },
    glass:    { aspect: 2.0,  share: 0.62, family: "",            weight: 700, align: "left",
                ink: "#ffffff", quiet: Qt.rgba(1, 1, 1, 0.62), around: 1, effect: "none" },
    polaroid: { aspect: 0.68, share: 1.0,  family: "Ink Free",    weight: 700, align: "center",
                ink: "#2b2b2b", quiet: "#6f6f6f", around: 1, effect: "none" },
    letter:   { aspect: 0.72, share: 1.0,  family: "Georgia",     weight: 400, align: "center",
                ink: "#241b15", quiet: "#7d6c58", around: 1, effect: "none" },
    minimal:  { aspect: 0.78, share: 1.0,  family: "Segoe UI",    weight: 900, align: "left",
                ink: "#111111", quiet: "#ababab", around: 1, effect: "none" },
    cd:       { aspect: 0.8,  share: 1.0,  family: "Bahnschrift", weight: 600, align: "left",
                ink: "#1c1c1e", quiet: "#8e8e93", around: 1, effect: "none" },
    ticket:   { aspect: 2.6,  share: 0.5,  family: "Bahnschrift", weight: 600, align: "left",
                ink: "#2b2622", quiet: "#a39a8f", around: 1, effect: "none" },
    cinema:   { aspect: 1.85, share: 0.55, family: "Segoe UI",    weight: 700, align: "center",
                ink: "#ffd75e", quiet: Qt.rgba(1, 0.84, 0.37, 0.5), around: 0, effect: "outline" },
    cyber:    { aspect: 0.78, share: 1.0,  family: "Bahnschrift", weight: 700, align: "left",
                ink: "#f2f6ff", quiet: Qt.rgba(0.55, 0.8, 0.88, 0.55), around: 1, effect: "none" },
    note:     { aspect: 0.92, share: 1.0,  family: "Ink Free",    weight: 700, align: "left",
                ink: "#1f3a8a", quiet: "#7f8fb8", around: 1, effect: "none" }
};

function style(look) {
    return styles[look] !== undefined ? styles[look] : styles.vinyl;
}

// How big the words are written, for a card this size.
function fontPx(look, w, h) {
    var px;
    switch (look) {
    case "glass":    px = h * 0.062; break;
    case "ticket":   px = h * 0.07; break;
    case "cinema":   px = h * 0.062; break;
    case "letter":   px = w * 0.055; break;
    case "polaroid": px = w * 0.05; break;
    case "minimal":  px = w * 0.058; break;
    case "cd":       px = w * 0.048; break;
    case "cyber":    px = w * 0.05; break;
    case "note":     px = w * 0.058; break;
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
    p.cut = Math.round(w * 0.08);
    p.frame = Math.round(w * 0.05);
    p.cyberHead = Math.round(w * 0.075);
    p.cyberTitle = Math.round(p.font * 1.55);
    p.cyberFoot = Math.round(w * 0.16);

    // The sticky note: the photo pinned at the top.
    p.notePad = Math.round(w * 0.09);
    p.notePhoto = Math.round(w * 0.3);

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
    case "cyber":
        top = p.frame + p.cyberHead + w * 0.05 + p.cyberTitle + p.font * 1.6;
        return Qt.rect(p.frame + w * 0.05, top, w - (p.frame + w * 0.05) * 2,
                       Math.max(1, h - top - p.frame - p.cyberFoot - w * 0.04));
    case "note":
        top = p.notePad + p.notePhoto + w * 0.08;
        return Qt.rect(p.notePad, top, w - p.notePad * 2, Math.max(1, h - top - p.notePad * 1.2));
    default:
        top = p.artTop + p.artSide + p.pad * 0.7;
        return Qt.rect(p.pad, top, w - p.pad * 2, Math.max(1, h - top - p.footHeight - p.pad * 1.6));
    }
}
