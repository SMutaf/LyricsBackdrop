import QtQuick

// A line on the stage of a style that follows the words: one of a few places
// that take turns, so that the line being sung, the one going and the one to
// come are each somewhere, and none is made afresh as it starts.
Item {
    id: root

    required property int index
    required property var sung

    // How many places there are, and how many lines back the first of them
    // reaches.
    property int places: 3
    property int behind: 1

    // How long before its start and after its end it is on the stage.
    property real before: 0
    property real after: 0.6

    // The line in this place, or none: before the first and after the last.
    readonly property int at: {
        const from = root.sung.current - root.behind;
        const here = from + (((root.index - from) % root.places) + root.places) % root.places;
        return here < root.sung.lines.length ? here : -1;
    }
    readonly property var line: root.at >= 0 ? root.sung.lines[root.at] : null
    readonly property bool sungNow: root.at >= 0 && root.at === root.sung.current

    readonly property bool shown: root.line !== null && root.sung.now >= root.line.s - root.before
                                  && root.sung.now < root.line.out + root.after * root.sung.pace

    // Whether the lyrics say when its words are sung.
    readonly property bool timed: root.line !== null && root.line.timed

    // How long ago one of its words came, and how long ago it left itself:
    // see Sung.qml. A place with no line has nothing in it to ask.
    function since(word) {
        return root.line !== null ? root.sung.since(root.line, word) : 1000;
    }
    function gone() {
        return root.line !== null ? root.sung.gone(root.line) : 1000;
    }

    // How long the word has been over, for one that is timed.
    function over(word) {
        return root.sung.now - word.e;
    }

    visible: root.shown
}
