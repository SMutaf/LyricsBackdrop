.pragma library
.import "screens.js" as Screens

// A split-flap board: what stands on each of its tiles, and how large the tiles
// can be for every line of a song to have the room it needs.

// The order of the letters on every drum, blank first, as on the boards of
// stations and airports.
var drum = Array.from(" ABCÇDEFGĞHIİJKLMNOÖPQRSŞTUÜVWXYZ0123456789.,'!?-&:");

// What is written over, under or into the letter before it, and has no tile of
// its own.
var marks = /[\u0300-\u036f\u0483-\u0489\u0591-\u05bd\u05bf-\u05c7\u0610-\u061a\u064b-\u065f\u0670\u06d6-\u06ed\u0900-\u0903\u093a-\u094f\u0951-\u0957\u0962\u0963\u0981-\u0983\u09bc-\u09cd\u0e31\u0e34-\u0e3a\u0e47-\u0e4e\u200d\u20e3\ufe0e\ufe0f]/;
var binds = /[\u094d\u09cd\u200d]$/;
// Written from the right.
var fromRight = /[\u0590-\u08ff\ufb1d-\ufdff\ufe70-\ufefc]/;
// Arabic letters, and the ones among them that do not reach for the next.
var arabic = /^[\u0620-\u064a\u066e-\u06d3]/;
var alone = /^[\u0621-\u0625\u0627\u0629\u062f-\u0632\u0648\u0649\u0671-\u0673\u0675-\u0677\u0688-\u0699\u06c0-\u06cb\u06cd\u06cf\u06d2\u06d3]/;
// As wide as they are high.
var square = /[\u1100-\u11ff\u2e80-\u9fff\uac00-\ud7af\uf900-\ufaff\uff00-\uff60]/;

function plain(text) {
    return text.normalize("NFC").replace(/[\u2018\u2019\u201b\u02bc\u00b4`]/g, "'").replace(/[\u201c-\u201f]/g, "\"")
               .replace(/[\u2010-\u2015]/g, "-");
}

// A word as what goes on its tiles.
function lettersOf(word) {
    var list = [], all = Array.from(word), i;
    for (i = 0; i < all.length; ++i) {
        if (list.length > 0 && (marks.test(all[i]) || binds.test(list[list.length - 1]))) {
            list[list.length - 1] += all[i];
        } else {
            list.push(all[i]);
        }
    }
    if (!arabic.test(word)) { return list; }
    // An Arabic letter has another shape for where in the word it stands, which
    // it still has on a tile of its own.
    return list.map(function (letter, n) {
        var before = n > 0 && arabic.test(list[n - 1]) && !alone.test(list[n - 1]) && arabic.test(letter);
        var after = n + 1 < list.length && arabic.test(letter) && !alone.test(letter) && arabic.test(list[n + 1]);
        return (before ? "\u200d" : "") + letter + (after ? "\u200d" : "");
    });
}

// The words of a line, which may come as its pieces with when each is sung.
function wordsOf(line) {
    var pieces = typeof line === "string" ? Screens.piecesOf(plain(line)) : line;
    return pieces.filter(function (piece) { return piece.text !== ""; }).map(function (piece) {
        return { letters: lettersOf(plain(piece.text)), space: piece.space, s: piece.s || 0 };
    });
}

// Where a word is broken that has to be: before the consonant a syllable begins
// with, as late as the row allows, or simply where the row ends.
var vowel = /[AEIOUYÂÊÎÔÛÄÖÜİÀÁÃÅÆÈÉËÌÍÏÒÓÕØÙÚaeiouyâêîôûäöüı]/;
function breakAt(letters, most) {
    for (var i = most; i > most / 2; --i) {
        if (i < letters.length - 1 && !vowel.test(letters[i]) && vowel.test(letters[i + 1])) { return i; }
    }
    return most;
}

// The words with every one that is longer than a row in as many parts as it takes.
function cut(words, columns) {
    var list = [];
    words.forEach(function (word) {
        var rest = word.letters, space = word.space;
        while (rest.length > columns) {
            var spelt = /^[A-Za-z\u00c0-\u024f]/.test(rest[0]), at = spelt ? breakAt(rest, columns - 1) : columns;
            list.push({ letters: rest.slice(0, at).concat(spelt ? ["-"] : []), space: space, s: word.s });
            rest = rest.slice(at);
            space = false;
        }
        list.push({ letters: rest, space: space, s: word.s });
    });
    return list;
}

function long(words, i, j) {
    var n = 0;
    for (var m = i; m < j; ++m) { n += words[m].letters.length + (m > i && words[m].space ? 1 : 0); }
    return n;
}

// How many rows the words take, or more than there ever are where one of them is
// longer than a row.
function rowsFor(words, columns) {
    var rows = 1, at = 0;
    for (var i = 0; i < words.length; ++i) {
        var n = words[i].letters.length, more = at === 0 ? n : at + n + (words[i].space ? 1 : 0);
        if (n > columns) { return 1e6; }
        if (more > columns) {
            ++rows;
            more = n;
        }
        at = more;
    }
    return rows;
}

// Where the words are broken to be in so many rows, each as near to the others in
// length as can be; nothing where they cannot be. What a break costs is what it
// leaves empty.
function evenly(words, columns, count) {
    var n = words.length, best = [], r, i, j;
    for (r = 0; r <= count; ++r) { best.push([]); }
    best[0][0] = { cost: 0, cut: 0 };
    for (r = 1; r <= count; ++r) {
        for (j = r; j <= n; ++j) {
            for (i = j - 1; i >= r - 1; --i) {
                var many = long(words, i, j);
                if (many > columns) { break; }
                if (!best[r - 1][i]) { continue; }
                var cost = best[r - 1][i].cost + (columns - many) * (columns - many);
                if (!best[r][j] || cost < best[r][j].cost) { best[r][j] = { cost: cost, cut: i }; }
            }
        }
    }
    if (!best[count][n]) { return null; }
    var cuts = [n];
    for (r = count, j = n; r > 0; --r) { j = best[r][j].cut; cuts.unshift(j); }
    return cuts;
}

// The words in as few rows as they go in, or one more where that stands them in the
// middle of a board of so many and leaves no short word by itself. Every tile of a row
// has its letter and when that is sung.
function rowsOf(line, columns, all) {
    var words = cut(wordsOf(line), columns), count = rowsFor(words, columns), rows = [];
    var right = words.some(function (word) { return fromRight.test(word.letters.join("")); });
    if (words.length === 0) { return rows; }
    var cuts = evenly(words, columns, count);
    if (count > 1 && count < all && (all - count) % 2 !== 0) {
        var more = evenly(words, columns, count + 1);
        if (more !== null && more.every(function (at, r) { return r === 0 || long(words, more[r - 1], at) > 3; })) { cuts = more; }
    }
    for (var r = 1; r < cuts.length; ++r) {
        var row = tilesOf(words.slice(cuts[r - 1], cuts[r]));
        rows.push(right ? turnedRound(row) : row);
    }
    return rows;
}

// What is on each tile of a row: a letter, when its word is sung, and its place in that.
var blank = { letter: " ", s: 0, nth: 0 };
function tilesOf(words) {
    return words.reduce(function (row, word, i) {
        return row.concat(i > 0 && word.space ? [blank] : [],
                          word.letters.map(function (letter, k) { return { letter: letter, s: word.s, nth: k }; }));
    }, []);
}

// The same of a line's pieces that are one row already, for whoever gives every letter
// the same room but has no board.
function rowOf(pieces) {
    var row = tilesOf(pieces.map(function (piece) { return { letters: lettersOf(piece.text), space: piece.space, s: piece.s || 0 }; }));
    return row.some(function (tile) { return fromRight.test(tile.letter); }) ? turnedRound(row) : row;
}

// A row that is read from the right, with what is read from the left in it, as
// numbers are, left as it is.
function turnedRound(row) {
    var out = [], run = [];
    for (var i = row.length - 1; i >= 0; --i) {
        if (/^[0-9A-Za-z\u00c0-\u024f]/.test(row[i].letter)) {
            run.unshift(row[i]);
        } else {
            out = out.concat(run);
            run = [];
            out.push(row[i]);
        }
    }
    return out.concat(run);
}

// What stands on each tile, row after row, with the words in the middle.
function laid(rows, columns, count) {
    var cells = [], first = Math.max(0, Math.floor((count - rows.length) / 2));
    for (var i = 0; i < columns * count; ++i) { cells.push(blank); }
    for (var r = 0; r < rows.length && r < count; ++r) {
        var start = Math.floor((columns - rows[r].length) / 2);
        for (var c = 0; c < rows[r].length; ++c) { cells[(first + r) * columns + start + c] = rows[r][c]; }
    }
    return cells;
}

// A board of so many rows in a room of so many pixels, beside a clock two digits
// wide and two high. Each digit is as large as a whole number of the tiles with
// the gaps between them, so the two stand on one grid.
function boardOf(rows, wide, high, pixel, aspect) {
    var gap = Math.max(2, Math.round(72 * pixel / rows)), apart = Math.round(52 * pixel);
    var tall = Math.floor((high * pixel + gap) / rows) - gap, digit = rows / 2 * (tall + gap) - gap;
    var under = Math.max(1, Math.round((0.58 * digit + gap) / (aspect * tall + gap)));
    var room = wide * pixel - apart + 2 * gap;
    var columns = Math.max(4, Math.round(room / (aspect * tall + gap)) - 2 * under);
    var across = Math.max(1, Math.floor(room / (columns + 2 * under)) - gap);
    return { rows: rows, columns: columns, gap: gap, apart: apart, tall: tall, across: across,
             digitTall: digit, digitAcross: under * (across + gap) - gap };
}

// The board with the largest tiles that every one of the lines fits on, and its
// letters: the ones every drum has and any others the song is written in.
function boardFor(lines, wide, high, pixel) {
    var words = lines.map(wordsOf), all = drum.slice(), had = {}, others = {}, wider = false, board, i;
    for (i = 0; i < all.length; ++i) { had[all[i]] = true; }
    words.forEach(function (line) {
        line.forEach(function (word) {
            word.letters.forEach(function (letter) {
                wider = wider || square.test(letter);
                if (!had[letter]) { others[letter] = true; }
            });
        });
    });
    // Tiles a little narrower are tried before ones that are lower as well: the
    // height is what makes a letter large.
    for (var step = 0; step < 12; ++step) {
        var rows = 4 + 2 * Math.floor(step / 2);
        board = boardOf(rows, wide, high, pixel, (wider ? 0.86 : 0.55) * (step % 2 ? 0.86 : 1));
        // One long word does not make the whole song small: past the usual size it
        // is broken instead.
        var fits = words.every(function (line) {
            return rowsFor(rows > 6 ? cut(line, board.columns) : line, board.columns) <= rows;
        });
        if (fits) { break; }
    }
    board.drum = all.concat(Object.keys(others).sort());
    return board;
}
