.pragma library
.import "screens.js" as Screens

// The way the words go round the statue: an oval that lies about her, a little lower in
// front than behind. Places along it are told by how far they are from the middle of its
// front, with more to the right of the display, and everything is measured in heights of
// hers, as she herself is.

// A line is on its way before its moment, and has so long for the way at most.
var lead = 0.95;
var sweep = 1.65;

// How far on a line goes in a second while it is there to be read, for so many of them.
var drift = 0.016;
var drifts = 8;

// How long a push of a new line turns her, and how long its wind is in her cloth.
var push = 3.0;
var gust = 2.6;

var steps = 360;

// How high she is on a display of that size, and where her middle is.
function standOn(wide, high) {
    var tall = high > wide;
    return { tall: tall, unit: tall ? Math.min(high * 0.66, wide * 1.25) : high * 0.90,
             x: wide / 2, y: high * (tall ? 0.50 : 0.494) };
}

// The oval on a display of that size: half as wide and half as deep as it is, how high it
// lies, how far it is to the middle of its back, how far to where it is seen to turn back,
// and how wide a row may be to stand on the front of it. Eye is how she is looked at.
function ovalOn(wide, high, eye) {
    var stand = standOn(wide, high), tall = stand.tall;
    var rx = tall ? wide * 0.40 / stand.unit : Math.min(wide * 0.405 / stand.unit, 0.98), rz = tall ? 0.40 : 0.52;
    var run = [0], edge = 0, most = 0, x = 0, z = rz;
    for (var i = 1; i <= steps; ++i) {
        var a = i / steps * Math.PI, nx = rx * Math.sin(a), nz = rz * Math.cos(a);
        run.push(run[i - 1] + Math.sqrt((nx - x) * (nx - x) + (nz - z) * (nz - z)));
        x = nx;
        z = nz;
        var seen = x * eye.x / (eye.x - z * eye.z);
        if (seen > most) { most = seen; edge = run[i]; }
    }
    return { rx: rx, rz: rz, y: tall ? 0.50 : 0.60, run: run, half: run[steps], edge: edge, front: edge * 1.42 };
}

// How far round that is, as an angle: nothing in front, and on past the middle of the back.
function angleAt(oval, s) {
    var side = s < 0 ? -1 : 1, d = Math.min(Math.abs(s), 2 * oval.half), over = d > oval.half;
    if (over) { d = 2 * oval.half - d; }
    var low = 0, high = steps;
    while (high - low > 1) {
        var middle = (low + high) >> 1;
        if (oval.run[middle] < d) { low = middle; } else { high = middle; }
    }
    var a = (low + Screens.clamp((d - oval.run[low]) / (oval.run[high] - oval.run[low]))) / steps * Math.PI;
    return side * (over ? 2 * Math.PI - a : a);
}

// From nothing to one: away quickly, and slow to come to rest.
function gone(k) {
    k = Screens.clamp(k);
    return k < 0.32 ? 0.32 * Math.pow(k / 0.32, 2) : 1 - 0.68 * Math.pow((1 - k) / 0.68, 2.6);
}

// How long a line that is on for so long takes to come, and the one before it to go: it is
// gone before the one after comes.
function sweepOf(lasts) { return Math.min(sweep, 0.85 * lasts); }

// How much later than the first a word sets off.
function lateOf(index, row, many, lasts) {
    return Math.min(0.030 * index + 0.02 * Math.abs(row), 0.12 * lasts * (index + 1) / Math.max(1, many));
}

// When a word that is sung so far into a line sets out, and how long it takes: every one in
// its turn, and the last of them, sung at `last`, early enough to be read before the line goes on.
var ride = 1.25, readFor = 0.7;
function setsOut(s, last, lasts) {
    var by = Math.max(0.3 * lasts, lasts - rideOf(lasts) * 0.6 - readFor);
    return last > by ? s * by / last : s;
}
function rideOf(lasts) { return Math.min(ride, 0.5 * lasts); }

// How far a word is from its place in the line: come is how far in its line is and left how
// far out again, both from nothing to one, and through is how much of its time it has had.
//   way    1 where a line is read from the left and -1 where from the right
//   reach  how far it is from the front to where none of the line is seen
function offOf(way, reach, come, left, through, lasts) {
    return way * (reach * (1 - gone(come)) - reach * gone(left) - drift * Math.min(drifts, lasts) * (through - 0.5) * gone(come));
}

// How far she has been turned by the lines that have come, and how much wind they still
// make: pushes is when each of the last ones came.
function pushedBy(pushes, now) {
    var turned = 0, wind = 0;
    pushes.forEach(function (at) {
        var v = Screens.clamp((now - at) / push), q = Screens.clamp((now - at) / gust);
        turned += v * v * v * (v * (6 * v - 15) + 10);
        wind += Math.pow(Math.sin(Math.PI * Math.pow(q, 0.6)), 2);
    });
    return { turned: turned, wind: Math.min(1, wind) };
}

// How far round she stands then, in each of the ways there are.
function turnOf(look, turned, now) {
    return look === "still" ? 0.12 : look === "turn" ? 0.30 - turned * 0.42 - now * 0.02
        : 0.04 - 0.62 * Math.sin(turned * 0.60 + now * 0.03 - 0.5);
}
