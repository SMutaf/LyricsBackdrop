.pragma library

// Letters seven lamps tall for the LED board's small lines: the song, the
// time and the line to come. A face drawn on a finer grid turns to crumbs at
// this size, so these are the letters such boards have always had, every
// stroke a lamp wide. Capitals only, as there.
//
// Each is its columns from left to right, a bit to a lamp, the lowest at the
// top.
var letters = {
    '!': [95],
    '"': [7, 0, 7],
    '#': [20, 127, 20, 127, 20],
    '$': [36, 42, 127, 42, 18],
    '%': [35, 19, 8, 100, 98],
    '&': [54, 73, 86, 32, 80],
    "'": [7],
    '(': [28, 34, 65],
    ')': [65, 34, 28],
    '*': [20, 8, 62, 8, 20],
    '+': [8, 8, 62, 8, 8],
    ',': [128, 96],
    '-': [8, 8, 8],
    '.': [64],
    '/': [96, 28, 3],
    '0': [62, 65, 65, 65, 62],
    '1': [66, 127, 64],
    '2': [98, 81, 73, 73, 70],
    '3': [34, 65, 73, 73, 54],
    '4': [24, 20, 18, 127, 16],
    '5': [39, 69, 69, 69, 57],
    '6': [62, 73, 73, 73, 50],
    '7': [1, 113, 9, 5, 3],
    '8': [54, 73, 73, 73, 54],
    '9': [38, 73, 73, 73, 62],
    ':': [20],
    ';': [128, 84],
    '<': [8, 20, 34, 65],
    '=': [20, 20, 20, 20],
    '>': [65, 34, 20, 8],
    '?': [2, 1, 89, 9, 6],
    '@': [62, 65, 93, 85, 30],
    'A': [126, 9, 9, 9, 126],
    'B': [127, 73, 73, 73, 54],
    'C': [62, 65, 65, 65, 34],
    'D': [127, 65, 65, 65, 62],
    'E': [127, 73, 73, 73, 65],
    'F': [127, 9, 9, 9, 1],
    'G': [62, 65, 73, 73, 122],
    'H': [127, 8, 8, 8, 127],
    'I': [65, 127, 65],
    'J': [32, 64, 64, 64, 63],
    'K': [127, 8, 20, 34, 65],
    'L': [127, 64, 64, 64, 64],
    'M': [127, 2, 4, 2, 127],
    'N': [127, 2, 4, 8, 127],
    'O': [62, 65, 65, 65, 62],
    'P': [127, 9, 9, 9, 6],
    'Q': [62, 65, 81, 33, 94],
    'R': [127, 9, 25, 41, 70],
    'S': [70, 73, 73, 73, 49],
    'T': [1, 1, 127, 1, 1],
    'U': [63, 64, 64, 64, 63],
    'V': [31, 32, 64, 32, 31],
    'W': [127, 32, 16, 32, 127],
    'X': [99, 20, 8, 20, 99],
    'Y': [3, 4, 120, 4, 3],
    'Z': [97, 81, 73, 69, 67],
    '[': [127, 65],
    ']': [65, 127],
    '_': [64, 64, 64, 64],
    '|': [127],
    '~': [8, 4, 8, 16, 8]
};

// What stands over a letter, two lamps above it, or hangs under it: the rows
// counted from the letter's top, and the columns out of five.
var marks = {
    "\u0300": [[-3, 1], [-2, 2]],
    "\u0301": [[-3, 3], [-2, 2]],
    "\u0302": [[-3, 2], [-2, 1], [-2, 3]],
    "\u0303": [[-3, 1], [-2, 2], [-3, 3]],
    "\u0304": [[-2, 1], [-2, 2], [-2, 3]],
    "\u0306": [[-3, 0], [-3, 4], [-2, 1], [-2, 2], [-2, 3]],
    "\u0307": [[-2, 2]],
    "\u0308": [[-2, 1], [-2, 3]],
    "\u030a": [[-3, 2], [-2, 1], [-2, 3]],
    "\u030b": [[-3, 2], [-2, 1], [-3, 4], [-2, 3]],
    "\u030c": [[-3, 1], [-3, 3], [-2, 2]],
    "\u0327": [[7, 2], [8, 1]],
    "\u0328": [[7, 3], [8, 4]]
};

// Letters that stand in for ones the board has not.
var instead = {
    "\u00c6": "AE", "\u0152": "OE", "\u00d8": "O", "\u0141": "L", "\u0110": "D", "\u00d0": "D",
    "\u00de": "TH", "\u1e9e": "SS", "\u00df": "SS",
    "\u2019": "'", "\u2018": "'", "\u201c": "\"", "\u201d": "\"", "\u201e": "\"", "\u00ab": "\"", "\u00bb": "\"",
    "\u2013": "-", "\u2014": "-", "\u2010": "-", "\u2011": "-", "\u2212": "-", "\u2026": "...", "\u00b7": "-", "\u2022": "-",
    "\u00a1": "!", "\u00bf": "?", "\u00d7": "X", "\u00a0": " ", "\u202f": " ", "\t": " "
};

// A text, already in capitals, in lamps: how many it is across, and an outline
// of them where a lamp is `pitch` wide. Nothing for a text with a letter in it
// the board has no way to show.
function set(text, pitch) {
    var out = "";
    var x = 0;
    var parts = text.normalize("NFD").split("");
    var last = null;
    function lamp(column, row, tall) {
        out += "M" + (column * pitch).toFixed(2) + " " + (row * pitch).toFixed(2) + "h" + pitch.toFixed(2)
               + "v" + (tall * pitch).toFixed(2) + "h" + (-pitch).toFixed(2) + "Z";
    }
    function put(sign) {
        if (sign === " ") {
            x += 3;
            last = null;
            return true;
        }
        var columns = letters[sign];
        if (columns === undefined) {
            return false;
        }
        for (var c = 0; c < columns.length; ++c) {
            // Lamps one under another are one piece.
            for (var row = 0; row < 8; ++row) {
                var from = row;
                while (row < 8 && (columns[c] >> row) & 1) {
                    ++row;
                }
                if (row > from) {
                    lamp(x + c, from, row - from);
                }
            }
        }
        last = { at: x, wide: columns.length };
        x += columns.length + 1;
        return true;
    }
    for (var i = 0; i < parts.length; ++i) {
        var sign = parts[i];
        if (marks[sign] !== undefined) {
            if (last !== null) {
                var shift = Math.floor((last.wide - 5) / 2);
                for (var m = 0; m < marks[sign].length; ++m) {
                    lamp(Math.max(0, last.at + marks[sign][m][1] + shift), marks[sign][m][0], 1);
                }
            }
            continue;
        }
        if (sign >= "\u0300" && sign <= "\u036f") {
            continue;
        }
        var word = instead[sign] !== undefined ? instead[sign] : sign;
        for (var k = 0; k < word.length; ++k) {
            if (!put(word[k])) {
                return null;
            }
        }
    }
    return { path: out, columns: Math.max(0, x - 1) };
}
