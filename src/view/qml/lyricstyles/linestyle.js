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
