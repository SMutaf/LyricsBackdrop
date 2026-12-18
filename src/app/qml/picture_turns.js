.pragma library

// The gallery's cards take their pictures one after another. A card's
// picture is a whole view of its look, drawn for most of a second; a dozen
// of them at once, as when the gallery first opens or an edit changes every
// card, was what made the window stop answering.
//
// Shared by every card, because a library is loaded once for the engine.

// Two at a time: one alone left a gallery of twenty a long while black;
// two keep the window answering.
var kAtOnce = 2;
var taking = [];
var waiting = [];

// The card asks for its turn; it is called back through startPicture()
// once there is room.
function ask(card) {
    if (taking.indexOf(card) >= 0 || waiting.indexOf(card) >= 0) {
        return;
    }
    waiting.push(card);
    next();
}

// The card is finished, or has gone: the next one may take its picture.
function done(card) {
    const at = waiting.indexOf(card);
    if (at >= 0) {
        waiting.splice(at, 1);
    }
    const busy = taking.indexOf(card);
    if (busy >= 0) {
        taking.splice(busy, 1);
    }
    next();
}

function next() {
    while (taking.length < kAtOnce && waiting.length > 0) {
        const card = waiting.shift();
        try {
            taking.push(card);
            card.startPicture();
        } catch (gone) {
            // A card destroyed while it waited.
            taking.splice(taking.indexOf(card), 1);
        }
    }
}
