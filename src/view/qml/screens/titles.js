.pragma library
.import "screens.js" as Screens
.import "../lyricstyles/singing.js" as Singing

// How the lines of Titles are set. Each line gets one of seven settings, and each of
// those is two things: a plan, which is made once for a line and says what is written,
// and frames, which say where all of it is at one moment of the song.
//
//   plan.cells   what each piece of type says, in which face, and from where in it
//                its place is counted, on a rule of 200 pixels
//   a frame      for each of the same pieces its box, the ground in it, the place, size
//                and turn of its type, and its colour
//
// Everything goes by when each word comes. Where that is not known they come with the
// line, and since then nothing new happens until the next one, no setting ever stands
// quite still.

// Ground, type and the third colour of each.
var palettes = [["#f4b81c", "#17130c", "#e8502c"], ["#17181c", "#f4efe6", "#ff6b57"],
                ["#2b46e0", "#fff3dc", "#ffb84d"], ["#f3ede2", "#c93a25", "#17181c"],
                ["#0e5a4a", "#f8c9d6", "#f4b81c"], ["#f8c9d6", "#47133a", "#d9402a"],
                ["#e5572a", "#17130c", "#fff3dc"], ["#dfe6ff", "#20207a", "#ff6b57"]];
function paletteOf(n) { return palettes[(n % palettes.length + palettes.length) % palettes.length]; }
// The ground and the type of one block among several.
function pairOf(palette, i) {
    return [[palette[0], palette[1]], [palette[2], palette[0]], [palette[1], palette[0]]][i % 3];
}

var kinds = ["mosaic", "pan", "rows", "full", "columns", "stairs", "repeat"];
var empty = { kind: "", cells: [] };
var off = { on: false, x: 0, y: 0, w: 1, h: 1, clip: false, ground: "", cx: 0, cy: 0, sx: 1, sy: 1, turn: 0,
            ink: "#000000", seen: 1 };

function wave(t, i) { return Math.sin(t * 0.9 + i * 2.1); }

// Type so large that its ink fills a box, but never so wide or so tall that the
// letters are no longer letters.
function filling(ink, w, h, tallest) {
    var sx = Math.max(1, w) / Math.max(1, ink.width), sy = Math.max(1, h) / Math.max(1, ink.height);
    return { sx: Math.min(sx, sy * 1.9), sy: Math.min(sy, sx * (tallest || 4)) };
}

// A piece whose place is the middle of its ink. A comma under it would only push the
// letters off to one side.
function centred(face, rule, words) {
    var text = words.replace(/[,.;:]+$/, "") || words, ink = rule.tightBoundingRect(text);
    return { face: face, text: text, ink: ink, px: -ink.x - ink.width / 2, py: -ink.y - ink.height / 2 };
}
// A piece whose place is where it starts on its base line.
function written(face, rule, text) { return { face: face, text: text, px: 0, py: 0, wide: rule.advanceWidth(text) }; }

// ---- the plans ------------------------------------------------------------------

//   faces   the rules of the two faces: tall is the narrow one, wide the broad one
//   words   the words as Said has them, and caps the same in capitals
//   posed   for a picture: all of the line is there at once, and none of it goes by
function planOf(line, faces, words, caps, timed, W, H, lasts, posed) {
    var kind = kinds[line % kinds.length];
    timed = timed && !posed;
    if (posed && kind === "repeat" && saidOf(faces, Screens.joined(caps, 0, caps.length), H).own > W - 104) { kind = "rows"; }
    // Too many words for a setting that gives each a place of its own.
    if (words.length > 9 && (kind === "columns" || kind === "stairs")) { kind = "rows"; }
    if (words.length > 14 && kind === "mosaic") { kind = "full"; }
    // With nothing to say when each word is on, a screen for each would only be a race.
    if (kind === "full" && !timed) { kind = "slide"; }
    if (kind === "pan" && !timed) { kind = "glide"; }

    // A line that is read from the right goes the other way across.
    var way = Singing.way(words.map(function (word) { return word.text; }).join(" ")) || 1;

    var plan = { kind: kind, timed: timed, posed: posed === true, words: words, W: W, H: H, lasts: lasts, way: way, cells: [] };
    makers[kind](plan, faces, caps);
    return plan;
}

// How something is said over and over in one of the five rows of a screen: how large, how
// wide it is on its own and with the room after it, and how far down its base line is.
function saidOf(faces, text, H) {
    var ink = faces.tall.tightBoundingRect(text), high = H / 5;
    var k = Math.min(1.12 * high / 200, 0.9 * high / Math.max(1, ink.height));
    return { k: k, own: faces.tall.advanceWidth(text) * k, wide: faces.tall.advanceWidth(text + "   ") * k,
             foot: (-ink.y - ink.height / 2) * k };
}

// The name of the song and who plays it, for where nobody sings.
function cardOf(faces, title, artist, W, H) {
    var plan = { kind: "rows", timed: false, card: true, W: W, H: H, words: [], cells: [], rows: [] };
    var rows = Screens.posterOf(faces.tall, title, W - 104, artist === "" ? H - 104 : (H - 104) * 0.74, 28);
    if (artist !== "") {
        var ink = faces.tall.tightBoundingRect(artist);
        rows.push({ text: artist, h: Math.min((H - 104) * 0.24, (W - 104) * ink.height / Math.max(1, ink.width)) });
    }
    rows.forEach(function (row, r) {
        plan.words.push({ s: 0.09 * r, e: 0 });
        plan.rows.push(rowOf(plan, faces.tall, "tall", [{ text: row.text, space: false }], r, row.h));
    });
    return plan;
}

// One row of a poster, a cell for each of its words, and at, where each begins.
function rowOf(plan, rule, face, words, first, h) {
    var gap = rule.advanceWidth("n n") - rule.advanceWidth("nn"), row = { first: first, count: words.length, h: h, up: 1, down: 0, all: 0, at: [] };
    var seen = Singing.seen(words.map(function (word, i) { return i; }), words.map(function (word) { return word.text; }));
    seen.forEach(function (i, k) {
        row.all += k > 0 && words[Math.max(i, seen[k - 1])].space ? gap : 0;
        row.at[i] = row.all;
        row.all += rule.advanceWidth(words[i].text);
    });
    words.forEach(function (word) {
        var cell = written(face, rule, word.text), ink = rule.tightBoundingRect(word.text);
        row.up = Math.max(row.up, -ink.y);
        row.down = Math.max(row.down, ink.y + ink.height);
        plan.cells.push(cell);
    });
    return row;
}

var makers = {
    rows: function (plan, faces, caps) {
        plan.rows = Screens.posterOf(faces.tall, caps, plan.W - 104, plan.H - 104, 28).map(function (row) {
            return rowOf(plan, faces.tall, "tall", caps.slice(row.from, row.to), row.from, row.h);
        });
    },
    slide: function (plan, faces, caps) {
        plan.rows = Screens.posterOf(faces.wide, caps, plan.W - 176, plan.H - 104, 34).map(function (row) {
            return rowOf(plan, faces.wide, "wide", caps.slice(row.from, row.to), row.from, row.h);
        });
    },
    full: function (plan, faces, caps) {
        plan.cells = caps.map(function (word) { return centred("tall", faces.tall, word.text); });
    },
    mosaic: function (plan, faces, caps) {
        plan.cells = caps.map(function (word) { return centred("tall", faces.tall, word.text); });
        // Each word cuts its share off what is left, across it or down.
        var w = plan.W, h = plan.H, much = caps.map(function (word) { return Math.sqrt(word.text.length + 1.5); });
        plan.cuts = caps.map(function (word, i) {
            var rest = much.slice(i).reduce(function (a, b) { return a + b; }, 0);
            var cut = { across: w > h * 1.05, k: i === caps.length - 1 ? 1 : Screens.clamp(much[i] / rest * 1.12, 0.2, 0.66) };
            var cw = cut.across ? w * cut.k : w, ch = cut.across ? h : h * cut.k, long_ = word.text.length;
            cut.stands = ch > cw * 1.5 && (long_ > 3 || (long_ > 1 && ch > cw * 2.2));
            if (cut.across) { w -= cw; } else { h -= ch; }
            return cut;
        });
    },
    pan: function (plan, faces) {
        var u = 0, k = 660 / 200;
        plan.at = plan.words.map(function (word) {
            var cell = written("wide", faces.wide, word.text), at = u + cell.wide * k / 2;
            plan.cells.push(cell);
            u += cell.wide * k + (word.space === false && u > 0 ? 40 : 180);
            return at;
        });
    },
    glide: function (plan, faces, caps) {
        var long_ = Screens.joined(caps, 0, caps.length).length;
        var count = Math.min(caps.length, Screens.clamp(Math.round(long_ / 20), 1, 4));
        var cuts = Screens.evenly(Screens.measured(faces.tall, caps), caps, count);
        for (var r = 0; r < count; ++r) {
            plan.cells.push(centred("tall", faces.tall, Screens.joined(caps, cuts[r], cuts[r + 1])));
        }
    },
    columns: function (plan, faces, caps) {
        plan.cells = caps.map(function (word) { return centred("tall", faces.tall, word.text); });
        plan.stands = caps.map(function (word) { return plan.W / caps.length < plan.H * 0.8 && word.text.length > 2; });
    },
    stairs: function (plan, faces, caps) {
        var u = 0, k = 336 / 200, right = 0;
        plan.at = caps.map(function (word, i) {
            var cell = written("wide", faces.wide, word.text), wide = cell.wide * k, at = [u + wide / 2, i * 289];
            cell.px = -cell.wide / 2;
            cell.py = 72;
            plan.cells.push(cell);
            right = Math.max(right, u + wide);
            u += wide * (plan.timed ? 0.5 : 0.2);
            return at;
        });
        plan.wide = right;
        plan.high = (caps.length - 1) * 289 + 336;
    },
    repeat: function (plan, faces, caps) {
        var said = plan.timed ? caps.map(function (word) { return word.text; }) : [Screens.joined(caps, 0, caps.length)];
        plan.cells.push({ face: "tall", text: "", px: 0, py: 0 });
        plan.said = said.map(function (text) {
            var row = saidOf(faces, text, plan.H), times = Math.min(40, Math.ceil(plan.W / Math.max(1, row.wide)) + 1);
            for (var r = 0; r < 5; ++r) {
                plan.cells.push({ face: "tall", text: new Array(times + 1).join(text + "   "), px: 0, py: 0 });
            }
            return row;
        });
    }
};

// ---- the frames -----------------------------------------------------------------

//   since   how long ago the word that comes s seconds into the line came, by its place;
//           or nothing while the line is only being made ready, when all of it is shown
//   t       where the song is, for what never stands still
function frameOf(plan, palette, since, t) {
    if (plan.kind === "") { return []; }
    var ago = plan.words.map(function (word, i) { return since === null ? 9 : since(word.s, i); });
    var frame = drawers[plan.kind](plan, palette, ago, since === null ? 0 : t);
    if (since === null) {
        frame = frame.map(function (cell) { return cell.on ? cell : Object.assign({}, cell, { on: true, sx: 1, sy: 1 }); });
    }
    return frame;
}

function cellOf(of) { return Object.assign({}, off, { on: true }, of); }

// The word being sung has the third colour and gives it back once it is over.
function inkOf(plan, palette, ago, i) {
    if (!plan.timed) { return palette[1]; }
    var cools = Screens.clamp((ago[i] - (plan.words[i].e - plan.words[i].s) - 0.1) / 0.3);
    return cools >= 1 ? palette[1] : cools <= 0 ? palette[2] : Screens.between(palette[2], palette[1], cools);
}

// How much of the room each of several has: it springs in, has more than the others
// while it is the last to have come, and then breathes a little.
function sharesOf(plan, ago, firsts, t, breath, extra) {
    return firsts.map(function (first, i) {
        var next = firsts[i + 1], grown = Screens.clamp(Singing.spring(ago[first] + 0.05, 1.7, 0.78), 0, 2);
        var most = !plan.timed ? 1 : next === undefined ? extra : Screens.mix(extra, 1, Screens.inOut((ago[next] + 0.02) / 0.45));
        return grown * (plan.timed && next === undefined ? 1 : most) * (1 + breath * wave(t, i));
    });
}

var drawers = {
    rows: function (plan, palette, ago, t) {
        var shares = sharesOf(plan, ago, plan.rows.map(function (row) { return row.first; }), t, plan.card ? 0.05 : plan.timed ? 0.07 : 0.13, 2.2);
        var on = 0, all = 0, usual = 0, y = 52, frame = [];
        plan.rows.forEach(function (row, r) { on += Math.min(1, shares[r]); all += shares[r] * row.h; usual = Math.max(usual, row.h); });
        var free = plan.H - 104 - 28 * Math.max(0, on - 1), wide = plan.W - 104;
        plan.rows.forEach(function (row, r) {
            var h = free * shares[r] * row.h / Math.max(usual * 0.6, all), sy = h / (row.up + row.down);
            var sx = Math.min(wide / Math.max(1, row.all), sy * 1.9), x = 52 + (wide - row.all * sx) / 2;
            for (var i = 0; i < row.count; ++i) {
                var n = row.first + i, k = Screens.out(ago[n] / 0.4, 5);
                frame.push(h < 2 || k <= 0 ? off : cellOf({
                    y: y - 2, w: plan.W, h: h + 4, clip: k < 1, cx: x + row.at[i] * sx, cy: row.up * sy + 2 + (1 - k) * h * 1.05,
                    sx: sx, sy: sy, ink: plan.card ? palette[plan.rows.length > 1 && r === plan.rows.length - 1 ? 2 : 1] : inkOf(plan, palette, ago, n) }));
            }
            y += h + 28 * Math.min(1, shares[r]);
        });
        return frame;
    },
    slide: function (plan, palette, ago, t) {
        var all = 0, y = 52, frame = [], breath = plan.rows.map(function (row, r) { return row.h * (1 + 0.08 * wave(t, r)); });
        breath.forEach(function (h) { all += h; });
        var free = plan.H - 104 - 34 * (plan.rows.length - 1), wide = plan.W - 176;
        plan.rows.forEach(function (row, r) {
            var side = r % 2 ? 1 : -1, k = Screens.out((ago[0] - r * 0.09) / 0.6, 5), h = free * breath[r] / all;
            var sy = h / (row.up + row.down), sx = Math.min(wide / Math.max(1, row.all), sy * 1.9);
            var x = 88 + (wide - row.all * sx) / 2 + side * ((1 - k) * plan.W - 44 * Math.sin(t * 0.8));
            for (var i = 0; i < row.count; ++i) {
                frame.push(k <= 0 ? off : cellOf({ y: y, w: plan.W, h: h, cx: x + row.at[i] * sx, cy: row.up * sy, sx: sx, sy: sy, ink: palette[r % 2 ? 2 : 1] }));
            }
            y += h + 34;
        });
        return frame;
    },
    full: function (plan, palette, ago) {
        var last = -1;
        ago.forEach(function (z, i) { last = z >= 0 ? i : last; });
        return plan.cells.map(function (cell, i) {
            var z = last < 0 ? 0 : Screens.out(ago[last] / 0.26, 5), way = [[1, 0], [0, 1], [-1, 0], [0, -1]][last < 0 ? 0 : last % 4];
            if (i !== last && (i !== last - 1 || z >= 1)) { return off; }
            var by = i === last ? 1 - z : -z, long_ = Screens.clamp(cell.text.length / 3.2, 0.34, 1);
            var size = filling(cell.ink, long_ * (plan.W - 180), plan.H - 184), q = 1 + 0.06 * (1 - Math.exp(-Math.max(0, ago[i]) / 1.4));
            return cellOf({ w: plan.W, h: plan.H, cx: plan.W / 2 + way[0] * by * plan.W, cy: plan.H / 2 + way[1] * by * plan.H,
                            sx: size.sx * q, sy: size.sy * q, ink: palette[i % 3 === 2 ? 2 : 1] });
        });
    },
    mosaic: function (plan, palette, ago, t) {
        var x = 0, y = 0, w = plan.W, h = plan.H;
        return plan.cells.map(function (cell, i) {
            var cut = plan.cuts[i], k = cut.k === 1 ? 1 : Screens.clamp(cut.k + 0.045 * wave(t, i), 0.12, 0.8);
            var cw = cut.across ? w * k : w, ch = cut.across ? h : h * k, z = Screens.out(ago[i] / 0.42, 5), pair = pairOf(palette, i + 1);
            var size = cut.stands ? filling(cell.ink, ch - 64, cw - 64) : filling(cell.ink, cw - 64, ch - 64);
            // It opens over all that is left, until the next one takes that.
            var box = cut.across ? w * z : w;
            var made = z <= 0 ? off : cellOf({
                x: plan.way < 0 ? plan.W - x - box : x, y: y, w: box, h: cut.across ? h : h * z, clip: true, ground: pair[0], ink: pair[1],
                cx: plan.way < 0 ? box - cw / 2 : cw / 2, cy: ch / 2 + (1 - z) * 120, sx: size.sx, sy: size.sy, turn: cut.stands ? -90 : 0 });
            if (cut.across) { x += cw; w -= cw; } else { y += ch; h -= ch; }
            return made;
        });
    },
    pan: function (plan, palette, ago, t) {
        var x = plan.at[0] - 1000, k = 660 / 200;
        plan.at.forEach(function (at, i) { x = Screens.mix(x, at, Screens.inOut((ago[i] + 0.16) / 0.34)); });
        return plan.cells.map(function (cell, i) {
            var pop = ago[i] > 0 ? 1 + 0.06 * Math.exp(-5 * ago[i]) : 1, wide = cell.wide * k, cx = plan.W / 2 + plan.way * (plan.at[i] - x) + 24 * Math.sin(t * 0.7);
            if (Math.abs(cx - plan.W / 2) > (plan.W + wide) / 2 + 60) { return off; }
            return cellOf({ w: plan.W, h: plan.H, cx: cx - wide * pop / 2, cy: plan.H / 2 + 218 * pop + 12 * Math.sin(t * 2), sx: k * pop, sy: k * pop,
                            ink: palette[ago[i] > 0 && i % 2 ? 2 : 1], seen: Screens.mix(0.2, 1, Screens.clamp(ago[i] / 0.08)) });
        });
    },
    glide: function (plan, palette, ago, t) {
        var count = plan.cells.length, high = (plan.H - 112 - 28 * (count - 1)) / count, k = Screens.out(ago[0] / 0.7, 5);
        var u = Screens.clamp(ago[0] / Math.max(2, Math.min(12, plan.lasts)));
        return plan.cells.map(function (cell, i) {
            // A word on its own is read at a glance and not along the way.
            var size = filling(cell.ink, plan.W * (!plan.posed && /\s/.test(cell.text) ? 1.45 : 0.9), high, 5), wide = cell.ink.width * size.sx, over = wide + 120 - plan.W, side = i % 2 ? -plan.way : plan.way;
            var x = over > 0 ? plan.W / 2 + side * over * (0.5 - u) : plan.W / 2 + 40 * side * Math.sin(t * 0.8);
            return ago[0] <= 0 ? off : cellOf({ w: plan.W, h: plan.H, cx: x + side * (1 - k) * plan.W * 1.3, cy: 56 + high / 2 + i * (high + 28),
                                               sx: size.sx, sy: size.sy, ink: palette[i % 2 ? 2 : 1] });
        });
    },
    columns: function (plan, palette, ago, t) {
        var shares = sharesOf(plan, ago, plan.words.map(function (word, i) { return i; }), t, plan.timed ? 0.09 : 0.2, 2), all = 0, x = 0;
        shares.forEach(function (share) { all += share; });
        return plan.cells.map(function (cell, i) {
            var w = plan.W * shares[i] / Math.max(0.7, all), pair = pairOf(palette, i), stands = plan.stands[i], at = plan.way < 0 ? plan.W - x - w : x;
            x += w;
            if (w < 2) { return off; }
            var size = stands ? filling(cell.ink, plan.H - 96, w - 52, 3) : filling(cell.ink, w - 56, plan.H - 96);
            return cellOf({ x: at, w: w + 1, h: plan.H, clip: true, ground: pair[0], ink: pair[1], cx: w / 2, cy: plan.H / 2,
                            sx: size.sx, sy: size.sy, turn: stands ? -90 : 0 });
        });
    },
    stairs: function (plan, palette, ago, t) {
        var n = plan.at.length - 1, x = plan.wide / 2, y = n * 289 / 2, turn = -0.04 + 0.014 * Math.sin(t * 0.6), k = 1;
        if (plan.timed) {
            x = plan.at[0][0];
            y = plan.at[0][1] - 520;
            turn = -0.12 + 0.012 * Math.sin(t * 0.6);
            plan.at.forEach(function (at, i) {
                var u = Screens.inOut((ago[i] + 0.14) / 0.36);
                x = Screens.mix(x, at[0], u);
                y = Screens.mix(y, at[1], u);
            });
        } else {
            k = Math.min((plan.W - 170) / plan.wide, (plan.H - 130) / plan.high, 1.5);
        }
        var c = Math.cos(turn), s = Math.sin(turn);
        return plan.cells.map(function (cell, i) {
            if (ago[i] <= 0) { return off; }
            var in_ = Singing.spring(ago[i], 2.4, 0.6);
            var dx = plan.way * (plan.at[i][0] - x) * k, dy = (plan.at[i][1] - y - (1 - in_) * 480 + 15 * Math.sin(t * 1.7 - i * 0.8)) * k;
            return cellOf({ w: plan.W, h: plan.H, cx: plan.W / 2 + dx * c - dy * s, cy: plan.H / 2 + dx * s + dy * c,
                            sx: 1.68 * k, sy: 1.68 * k, turn: (turn + (1 - in_) * 0.3) * 180 / Math.PI,
                            ink: plan.timed ? inkOf(plan, palette, ago, i) : palette[i % 2 ? 2 : 1], seen: Screens.clamp(ago[i] / 0.1) });
        });
    },
    repeat: function (plan, palette, ago, t) {
        var high = plan.H / 5, k = Screens.out(ago[0] / 0.5, 5), last = plan.timed ? -1 : 0, frame = [], i, r;
        frame.push(cellOf({ x: plan.W / 2 * (1 - k), y: 2 * high, w: plan.W * k, h: high, ground: palette[2] }));
        for (i = 0; i < plan.said.length; ++i) {
            var said = plan.said[i];
            for (r = 0; r < 5; ++r) {
                // From the middle row outwards.
                var late = Math.abs(r - 2) * 0.035, z = Screens.out((ago[i] - late) / 0.24, 5);
                var next = plan.timed && i + 1 < plan.said.length ? Screens.out((ago[i + 1] - late) / 0.24, 5) : 0;
                if (z <= 0 || next >= 1) { frame.push(off); continue; }
                var run = (r % 2 ? -1 : 1) * t * (plan.timed ? 140 : 230) + r * 0.4 * said.wide;
                // The bright one has it whole and in the middle where nothing moves.
                if (plan.posed && r === 2) { run = (plan.W - said.own) / 2; }
                var x = (run % said.wide + said.wide) % said.wide - said.wide;
                frame.push(cellOf({ y: r * high, w: plan.W, h: high, clip: true, cx: x, cy: high / 2 + said.foot + (1 - z) * high - next * high,
                                    sx: said.k, sy: said.k, ink: palette[r === 2 ? 0 : 1], seen: r === 2 ? 1 : 0.28 + 0.14 * (r % 2) }));
            }
        }
        return frame;
    }
};
