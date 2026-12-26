.pragma library
.import "screens.js" as Screens

// How the smoke goes by the song. A new song: it bursts out as it is, and is all at once
// held back. From there its front stays about where it is while smoke goes on coming out
// of the corner and through it, slowly, for as long as the song lasts. Towards the end
// that flow comes to a stand and turns, and the last seconds draw it all in again, so that
// the display is empty when the song is over.

// How long it bursts, how far it runs on after that, how much faster than it came it is
// drawn in, how long before the song is over it is gone, how fast it flows in between, how
// long before the end that turns, and how quickly the smoke of a song that was left in the
// middle is drawn in.
var burst = 2.6, reach = 0.17, pull = 1.10, rest = 0.35, slow = 0.030, turn = 6.6, late = 0.85;

// As far as its front gets.
var most = burst + reach;

function front(v) { return v <= 0 ? 0 : v < burst ? v : burst + reach * (1 - Math.exp(-(v - burst) / reach)); }

// since: how long it has been coming out; left: how long the song still has, or a very
// large number where nobody knows.
//   front  how far it has got          flow  how fast smoke goes by
//   home   how round its billows are   calm  how much it breathes and sways
function at(since, left) {
    var pulled = (left - rest) * pull;
    var held = since < burst ? 0 : 1 - Math.exp(-(since - burst) / reach);
    var tail = pulled < burst ? 0 : 1 - Math.exp(-(pulled - burst) / reach);
    var back = Screens.smooth(turn, turn - 1.7, left - rest);
    return {
        front: Math.min(front(since), front(pulled)),
        flow: slow * held * tail * Screens.mix(1, -1.7, back),
        home: 0.42 * Screens.smooth(burst, burst + 16, since) * Screens.smooth(burst, burst + 3.6, pulled),
        calm: held * Screens.smooth(burst, burst + 2.5, pulled) * Screens.smooth(0, 5, since - burst)
    };
}

// That of a song that was left in the middle, so many seconds after: from how it stood then.
function drawnIn(stood, seconds) {
    var k = Screens.clamp(seconds / late);
    return { front: stood.front * (1 - k * k * (1.6 - 0.6 * k)), flow: 0, home: stood.home * (1 - k), calm: stood.calm * (1 - k) };
}

// Where a word is: thrown out of the smoke, held back with it, carried along, and pushed on
// out of the picture when the next line comes.
//   w     its place in the line, cx and cy from the middle of the line, which of how many
//         it is, and two numbers drawn for it, one and two, from minus a half to a half
//   o     the display, wide and high; mx and my, the middle of the line; size, of the
//         letters; lasts, how long the line does; flow, how much smoke has gone by
//   age   how long the line has been on, and left how long it still is
var comes = 0.52, goes = 0.62;

function wordAt(w, o, age, left) {
    var gap = Math.min(0.075, 0.5 / w.many), after = w.nth * gap, u = (age - after) / comes;
    var on = (left - w.nth * gap * 0.45) / goes;
    var off = Math.pow(1 - Screens.clamp(u), 1.35), gone = Math.pow(1 - Screens.clamp(on), 2.2);
    var wave = Math.sin(o.flow * 21 - (o.mx + w.cx) / o.wide * 5.2);
    var held = Screens.clamp((age - after - comes) / Math.max(1, o.lasts - comes - goes));
    var drift = (held - 0.5) * o.size * 0.34 * (1 + w.two * 0.7), far = o.wide * 0.80 + w.cx * 0.55;
    return {
        x: o.mx + w.cx * (1 + 0.025 * held) + 0.87 * drift - off * far + gone * o.wide * 0.42,
        y: o.my + w.cy * (1 + 0.05 * held) - 0.49 * drift * 0.8 + off * (o.high * 0.86 - w.cy)
           - gone * o.high * (0.30 + 0.16 * w.two) + (w.one * 0.10 + wave * 0.055) * o.size,
        big: (1 + w.two * 0.05 + 0.035 * held) * Screens.mix(1, 0.42, off) * (1 + 0.16 * gone),
        turned: w.one * 0.085 * (1 - held * 0.9) - off * (0.5 + w.two * 1.6) + wave * 0.012 + gone * w.one * 0.5,
        there: u > 0 && on > 0,
        off: off,
        fade: 1 - Screens.smooth(0.25, 1, gone)
    };
}
