import QtQuick

import "screens.js" as Screens
import "../lyricstyles/singing.js" as Singing

// A turn that knows when each of its words is sung, for a screen that can show it.
// Where the lyrics do not say, the words come together with their line.
Turn {
    id: said

    readonly property var words: Screens.wordsOf(said.it, said.text)
    readonly property bool timed: said.words.timed

    // The words for whoever sets each by itself, and nothing where they come with their
    // line, which is then set as a whole.
    readonly property var pieces: said.timed ? said.words.list : []
    readonly property var capitals: said.pieces.map(word => Object.assign({}, word, { text: said.s.capitals(word.text) }))

    // Whether it is read from the right.
    readonly property bool fromRight: Singing.way(said.text) < 0

    // How long ago the word that comes `s` seconds into the line, the `i`th of them, came,
    // or how long until it does, below nothing.
    function since(s, i) {
        return said.coming ? 9 : said.n !== said.s.k ? said.s.t + said.s.lead - said.it.t - s : said.s.sung(s, i);
    }

    // The same for a shader, which has all of the line in one picture: the words are
    // written in it in colours that say when they are sung, and what it has to know
    // besides is in here. See sung.glsl.
    readonly property real span: said.timed ? Math.max(0.5, said.words.list[said.words.list.length - 1].s) : 0
    readonly property bool telling: said.timed && said.n === said.s.k && !said.s.posed
    readonly property vector4d told: said.telling ? Qt.vector4d(said.s.into, said.s.held, said.s.newly, said.span) : Qt.vector4d(9, 0, 9, 0)
    function tone(s) { return Qt.rgba(1, said.span > 0 ? s / said.span : 0, 0, 1); }

    // The two words that came last, which are the ones still on their way in: when each is
    // sung, as a share of that, and how long ago it came.
    readonly property vector4d late: {
        const list = [0, 9, 0, 9];
        for (let i = said.telling ? said.words.list.length - 1 : -1, found = 0; i >= 0 && found < 2; --i) {
            const ago = said.since(said.words.list[i].s, i);
            // Sung at once with the one after it, it is found along with it.
            if (ago >= 0 && (found === 0 || said.words.list[i].s < list[0] * said.span - 0.02)) {
                list[found * 2] = said.words.list[i].s / said.span;
                list[found * 2 + 1] = ago;
                ++found;
            }
        }
        return Qt.vector4d(list[0], list[1], list[2], list[3]);
    }
}
