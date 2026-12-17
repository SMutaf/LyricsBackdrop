.pragma library

// What the line styles share: reading a line, breaking it into rows and
// picking things out of it. Nothing here knows when a word is sung, because
// nothing says: the lyrics give when each line starts and no more.

// The text of the line at that index, or nothing outside the song.
function lineAt(lyrics, index) {
    if (!lyrics || index < 0 || index >= lyrics.lines.length) {
        return "";
    }
    return lyrics.lines[index];
}

function wordsOf(text) {
    return text.trim().split(/\s+/).filter(word => word.length > 0);
}

// The line in at most `most` rows, as even in length as whole words allow,
// so that each row can be stretched to the same width without one of them
// being squeezed to nothing.
function rowsOf(text, most) {
    const all = wordsOf(text);
    if (all.length <= 1) {
        return all;
    }

    const letters = all.join("").length;
    const count = Math.max(1, Math.min(most, all.length, Math.round(letters / 7)));
    const each = letters / count;

    const rows = [];
    let row = [];
    let done = 0;
    for (let i = 0; i < all.length; ++i) {
        row.push(all[i]);
        done += all[i].length;
        const wordsLeft = all.length - i - 1;
        const rowsLeft = count - rows.length - 1;
        if (rowsLeft > 0 && wordsLeft >= rowsLeft && (done >= each * (rows.length + 1) || wordsLeft === rowsLeft)) {
            rows.push(row.join(" "));
            row = [];
        }
    }
    if (row.length > 0) {
        rows.push(row.join(" "));
    }
    return rows;
}

// The longest word of the line, without the punctuation round it: what a
// style that sets one word large sets.
function longestWord(text) {
    let best = "";
    for (const word of wordsOf(text)) {
        const bare = word.replace(/^[^\p{L}\p{N}]+|[^\p{L}\p{N}]+$/gu, "");
        if (bare.length > best.length) {
            best = bare;
        }
    }
    return best;
}

// A few numbers from nothing to one, the same every time for the same text,
// so that a line cut out of a magazine is cut the same way each time it is
// sung.
function randoms(text, count) {
    let h = 1779033703 ^ text.length;
    for (let i = 0; i < text.length; ++i) {
        h = Math.imul(h ^ text.charCodeAt(i), 3432918353);
        h = (h << 13) | (h >>> 19);
    }
    const out = [];
    for (let i = 0; i < count; ++i) {
        h = Math.imul(h ^ (h >>> 16), 2246822507);
        h = Math.imul(h ^ (h >>> 13), 3266489909);
        h ^= h >>> 16;
        out.push((h >>> 0) / 4294967296);
    }
    return out;
}

function escaped(text) {
    return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
}

function padded(number) {
    return number < 10 ? "0" + number : String(number);
}

// The largest type size, no larger than `base`, at which `text` set in the
// font `measure` holds (a FontMetrics at size `base`) fits a box: broken at
// spaces the way a text breaks it, into no more than `rows` rows, with no
// word wider than the box -- a word cannot be broken, so one too long runs
// out past the side -- and the rows no taller than it.
//
// `gap` is the room between words as a share of the type size, for words
// laid out as pieces of their own; the space of the font otherwise.
// `padAcross` and `padDown` are the padding round the words, as a share of
// the type size, both sides together, for a style whose panel grows with the
// type. `lineHeight` is the text's own. A box so small that nothing fits is
// given `smallest`, and the text's own eliding takes care of the rest.
function fitSize(measure, text, base, box) {
    const width = box.width;
    const height = box.height === undefined ? Infinity : box.height;
    const rows = box.rows === undefined ? 1000 : Math.max(1, box.rows);
    const lineHeight = box.lineHeight === undefined ? 1.0 : box.lineHeight;
    const padAcross = box.padAcross === undefined ? 0 : box.padAcross;
    const padDown = box.padDown === undefined ? 0 : box.padDown;
    const smallest = Math.min(base, box.smallest === undefined ? 10 : box.smallest);
    // The room between words, as a share of the type size, for words laid
    // out as pieces of their own rather than as one text.
    const gap = box.gap;

    const all = wordsOf(text);
    if (all.length === 0 || width <= 0 || base <= 0) {
        return base;
    }
    const widths = all.map(word => measure.advanceWidth(word));
    const space = gap === undefined ? measure.advanceWidth(" ") : gap * base;
    const rowHeight = measure.height * lineHeight;

    let size = base;
    for (let tries = 0; tries < 60; ++tries) {
        const k = size / base;
        const across = width - padAcross * size;
        const down = height - padDown * size;
        let count = 1;
        let used = 0;
        let fits = across > 0 && down > 0;
        for (let i = 0; fits && i < widths.length; ++i) {
            const word = widths[i] * k;
            if (word > across) {
                fits = false;
            } else if (used === 0) {
                used = word;
            } else if (used + space * k + word <= across) {
                used += space * k + word;
            } else {
                count += 1;
                used = word;
            }
        }
        fits = fits && count <= rows && count * rowHeight * k <= down;
        if (fits || size <= smallest) {
            break;
        }
        size = Math.max(smallest, size * 0.94);
    }
    return Math.max(smallest, Math.floor(size));
}

// The longest piece of the text between spaces, punctuation and all: the
// part a text that breaks only between words can never make narrower.
function longestPiece(text) {
    let best = "";
    for (const word of wordsOf(text)) {
        if (word.length > best.length) {
            best = word;
        }
    }
    return best;
}

// The largest type size, no larger than `size`, at which a word measuring
// `hundred` across at a size of a hundred fits in `width`. What keeps a text
// that shrinks to fit its box from running out past the side of it: its
// fitting only ever breaks between words, so a word wider than the box at
// the smallest size it allows stayed wider than the box.
function wordCap(size, hundred, width) {
    if (hundred <= 0 || width <= 0) {
        return size;
    }
    return Math.max(1, Math.min(size, Math.floor(100 * width * 0.98 / hundred)));
}
