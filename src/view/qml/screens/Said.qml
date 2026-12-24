import QtQuick

import "screens.js" as Screens

// A turn that knows when each of its words is sung, for a screen that can show it.
// Where the lyrics do not say, the words come together with their line.
Turn {
    id: said

    readonly property var words: Screens.wordsOf(said.it, said.text)
    readonly property bool timed: said.words.timed

    // How long ago the word that comes `s` seconds into the line came, or how long
    // until it does, below nothing. The `i` is its place, for words that are all there
    // already as the song is moved into the middle of a line: those come in again.
    function since(s, i) {
        if (said.coming) {
            return 9;
        }
        if (said.n !== said.s.k) {
            return said.s.t + said.s.lead - said.it.t - s;
        }
        const ago = said.s.into - s;
        return ago < 0 ? ago : Math.min(ago + said.s.held, said.s.newly - Math.min(0.03 * i, 0.3));
    }
}
