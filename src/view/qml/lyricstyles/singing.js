.pragma library

// What the styles that can follow each word share: the song as lines that
// know when each is sung, the words set in rows, and the curves things move
// along. Every one of these styles is a function of where the song is, so
// that a song moved along or sent back is simply drawn where it is now.

function clamp(x, low, high) {
    const from = low === undefined ? 0 : low;
    const to = high === undefined ? 1 : high;
    return Math.min(to, Math.max(from, x));
}

function lerp(from, to, share) {
    return from + (to - from) * share;
}

// Fast at first and settling; fast and settling late; slow at both ends.
function out3(x) { return 1 - Math.pow(1 - clamp(x), 3); }
function out5(x) { return 1 - Math.pow(1 - clamp(x), 5); }
function in3(x) { return Math.pow(clamp(x), 3); }
function io3(x) {
    const at = clamp(x);
    return at < 0.5 ? 4 * at * at * at : 1 - Math.pow(-2 * at + 2, 3) / 2;
}

// A spring let go at nothing and coming to rest at one, `x` seconds later: it
// swings `rate` times a second and is held back by `held`, which at one stops
// it overshooting.
function spring(x, rate, held) {
    if (x <= 0) {
        return 0;
    }
    const w = 2 * Math.PI * rate;
    if (held >= 1) {
        return 1 - Math.exp(-w * x) * (1 + w * x);
    }
    const d = w * Math.sqrt(1 - held * held);
    return 1 - Math.exp(-held * w * x) * (Math.cos(d * x) + held * w / d * Math.sin(d * x));
}

// A number from nothing to one, always the same for the same `i`.
function chance(i) {
    const s = Math.sin(i * 127.1 + 311.7) * 43758.5453;
    return s - Math.floor(s);
}

function mixed(a, b, share) {
    const k = clamp(share);
    return Qt.rgba(lerp(a.r, b.r, k), lerp(a.g, b.g, k), lerp(a.b, b.b, k), lerp(a.a, b.a, k));
}

function brightness(colour) {
    return 0.299 * colour.r + 0.587 * colour.g + 0.114 * colour.b;
}

// The song as the styles read it: a list of its lines, each
//
//   n      its place among the lines with words, which these are
//   s      when it starts, in seconds
//   out    when it goes: as the next one starts, or as the pause after it
//          begins
//   rest   how long that pause is, or nothing
//   next   when the next line starts, or never
//   timed  whether the lyrics say when each of its words is sung
//   words  its words: t, the text; i, its place in the line; f, its place in
//          the song; and s and e, when it is sung, for a line that is timed
//
// The empty lines, which mark the pauses, are not among them.
function linesOf(texts, times, timings) {
    const lines = [];
    let last = null;
    let place = 0;
    for (let at = 0; at < texts.length; ++at) {
        const from = times[at] / 1000;
        const text = texts[at].trim();
        if (text === "") {
            if (last !== null && last.out === Infinity) {
                last.out = from;
            }
            continue;
        }

        const told = timings !== undefined && timings[at] !== undefined ? timings[at] : [];
        const line = { n: lines.length, at: at, s: from, out: Infinity, next: Infinity, rest: 0,
                       text: text, timed: told.length > 0, words: [] };
        if (line.timed) {
            for (let i = 0; i < told.length; ++i) {
                line.words.push({ t: told[i].text, i: i, f: place++, s: told[i].startMs / 1000,
                                  e: Math.max(told[i].startMs + 60, told[i].endMs) / 1000 });
            }
        } else {
            for (const word of text.split(/\s+/)) {
                line.words.push({ t: word, i: line.words.length, f: place++, s: from, e: from });
            }
        }
        if (last !== null) {
            last.next = from;
            last.rest = last.out === Infinity ? 0 : from - last.out;
            last.out = Math.min(last.out, from);
        }
        lines.push(line);
        last = line;
    }
    return lines;
}

// The last of the lines that has begun once the lyrics are at `at` among all
// their lines, empty ones too; none before the first.
function currentOf(lines, at) {
    let low = 0;
    let high = lines.length;
    while (low < high) {
        const middle = (low + high) >> 1;
        if (lines[middle].at <= at) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    return low - 1;
}

// The word of the line being sung at `now`, or none before its first.
function wordAt(line, now) {
    let at = -1;
    while (at + 1 < line.words.length && now >= line.words[at + 1].s) {
        ++at;
    }
    return at;
}

function greedy(widths, space, most) {
    const rows = [[]];
    let used = 0;
    for (let i = 0; i < widths.length; ++i) {
        let row = rows[rows.length - 1];
        if (row.length > 0 && used + space + widths[i] > most) {
            row = [];
            rows.push(row);
            used = 0;
        }
        used += (row.length > 0 ? space : 0) + widths[i];
        row.push(i);
    }
    return rows;
}

// The same in as few rows, or fewer than `count`, and those as even as they
// can be. `most` is how wide a row may be at the widest, if that is bounded.
function evenly(widths, space, count, most) {
    let low = Math.max(...widths);
    let high = most === undefined ? widths.reduce((sum, w) => sum + w + space, 0) : most;
    for (let tries = 0; tries < 18; ++tries) {
        const middle = (low + high) / 2;
        if (greedy(widths, space, middle).length <= count) {
            high = middle;
        } else {
            low = middle;
        }
    }
    return greedy(widths, space, high + 0.0001);
}

// A word in the pieces it can be drawn in one by one: its letters, each with
// the marks set on it. A script whose letters join or change shape beside each
// other is left whole.
function pieces(text) {
    if (/[\u0590-\u08ff\u0900-\u0dff\u0e00-\u0eff\u1000-\u109f\u1780-\u17ff\ufb1d-\ufefc]/.test(text)) {
        return [text];
    }
    const out = [];
    for (const letter of text) {
        if (out.length > 0 && /[\u0300-\u036f\u200d\ufe00-\ufe0f]/.test(letter)) {
            out[out.length - 1] += letter;
        } else {
            out.push(letter);
        }
    }
    return out;
}

// Which way a text is read, as its first letter has it: 1 from the left, -1 from
// the right, and 0 where there is no letter in it.
function way(text) {
    const first = /[A-Za-z\u00aa-\u02af\u0370-\u1fff\u2c00-\ud7ff\ufb00-\ufefc]/.exec(text);
    return first === null ? 0 : /[\u0590-\u08ff\ufb1d-\ufdff\ufe70-\ufefc]/.test(first[0]) ? -1 : 1;
}

// The words of a row from the left to the right of it. In a line that is read
// from the right they stand the other way round, but for the ones among them
// that are read from the left, and the same the other way about.
//   row     which of the words are in it, as they are sung
//   texts   what every word of the line says
function seen(row, texts) {
    if (row.every(i => way(texts[i]) >= 0) && way(texts.join(" ")) >= 0) {
        return row;
    }
    const base = way(texts.join(" ")) || 1;
    const out = [];
    let other = [];
    for (const i of row) {
        if ((way(texts[i]) || base) === base) {
            out.push(...other, i);
            other = [];
        } else {
            other.unshift(i);
        }
    }
    out.push(...other);
    return base < 0 ? out.reverse() : out;
}

// How wide a row is, and where the middle of each of its words is from the
// middle of it: at, by the word's place in the line.
function stood(row, texts, widths, space) {
    const across = row.reduce((sum, i) => sum + widths[i] + space, -space);
    const at = {};
    let x = -across / 2;
    for (const i of seen(row, texts)) {
        at[i] = x + widths[i] / 2;
        x += widths[i] + space;
    }
    return { across: across, at: at };
}

// The words set in rows about as long as each other, and smaller than asked
// where they would not fit otherwise. `wide` gives how wide a text is at a
// size of one. `how` holds
//
//   size    the largest type size
//   width   the widest a row may be
//   height  the tallest all of them together may be, if that is bounded
//   rows    the most rows
//   step    a row's height as a share of the type size
//   gap     the room between two words as a share of the type size; the
//           font's own space otherwise
//   pad     room round each word, both sides together, as such a share
//
// Comes back with the size, the rows' widths, how wide and how tall it all
// is, and each word with where its middle is from the middle of the whole.
function set(words, wide, how) {
    const step = how.step === undefined ? 1.15 : how.step;
    const pad = how.pad === undefined ? 0 : how.pad;
    const gap = how.gap === undefined ? wide(" ") : how.gap;
    const height = how.height === undefined ? Infinity : how.height;
    const texts = words.map(word => word.t);
    const ones = texts.map(text => wide(text) + pad);
    const widest = Math.max(0.01, ...ones);

    let size = Math.min(how.size, how.width / widest);
    let rows = [];
    for (let tries = 0; tries < 80; ++tries) {
        rows = greedy(ones, gap, how.width / size);
        if ((rows.length <= how.rows && rows.length * step * size <= height) || size < 1) {
            break;
        }
        size *= 0.96;
    }

    // As even as they can be in that many.
    if (rows.length > 1) {
        rows = evenly(ones, gap, rows.length, how.width / size);
    }

    const out = { size: size, step: step * size, rows: rows.length, width: 0, widths: [],
                  height: rows.length * step * size, words: [] };
    rows.forEach((row, r) => {
        const own = stood(row, texts, ones, gap);
        out.widths.push(own.across * size);
        out.width = Math.max(out.width, own.across * size);
        for (const i of row) {
            const word = words[i];
            out.words.push({ t: word.t, i: word.i, f: word.f, s: word.s, e: word.e, x: own.at[i] * size,
                             y: (r - (rows.length - 1) / 2) * step * size, w: ones[i] * size, row: r, size: size });
        }
    });
    return out;
}

// A colour a little round the wheel and lighter or darker: what the far end
// of a bubble's shade is made of.
function shifted(colour, turn, light) {
    const hue = colour.hslHue < 0 ? 0 : colour.hslHue;
    return Qt.hsla((hue + turn + 1) % 1, colour.hslSaturation,
                   clamp(colour.hslLightness + light, 0.05, 0.95), 1);
}
