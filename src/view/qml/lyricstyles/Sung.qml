import QtQuick

import lw.view
import "singing.js" as Singing

// The ground of a style that can follow each word as it is sung.
//
// It knows where the song is, has its lines and when each comes and goes, and
// gives the style a stage to be drawn on: a picture at least `frameWidth` by
// `frameHeight`, as large as fits the box, with the rest of the box round it.
// A style built on this has no size of its own to think of.
//
// A line whose words are timed is shown word by word and any other as a line,
// each line by itself: a song may have some of either. Every one is shown as a
// line where the style has been told to go by those.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    // The smallest stage the style can be drawn on, in its own units, and the
    // one it has: as many units across and down as the box holds.
    property real frameWidth: 640
    property real frameHeight: 360
    readonly property real unit: Math.max(0.001, Math.min(root.width / root.frameWidth,
                                                          root.height / root.frameHeight))
    readonly property real across: root.width / root.unit
    readonly property real down: root.height / root.unit

    // How many of the screen's own dots one of those units is, for a picture
    // of part of the stage to be drawn as finely as the rest of it.
    readonly property real finely: root.unit * Pixels.ratio

    // The type: the one chosen, or the style's own.
    property string ownFamily: ""
    property int weight: Font.DemiBold
    readonly property string family: root.words && root.words.fontFamily !== "" ? root.words.fontFamily
                                     : root.ownFamily !== "" ? root.ownFamily : Qt.application.font.family

    readonly property color ink: root.host ? root.host.activeColor : "white"
    readonly property color accent: root.host ? root.host.accentColor : "white"

    // The song.
    readonly property bool byLine: root.words !== null && root.words.wordByWord === false
    readonly property var lines: root.lyrics && root.lyrics.hasSyncedLyrics
                                 ? Singing.linesOf(root.lyrics.lines, root.lyrics.lineTimes,
                                                   root.byLine ? [] : root.lyrics.lineWords)
                                 : []
    readonly property int current: root.lyrics ? Singing.currentOf(root.lines, root.lyrics.activeLineIndex) : -1
    readonly property var line: root.current >= 0 && root.current < root.lines.length
                                ? root.lines[root.current] : null

    // Where the song is, in seconds. Kept to the line the lyrics say is being
    // sung, which is decided elsewhere and comes a moment apart from this.
    property real now: 0

    // How long everything takes against how long it was drawn to take, from
    // the duration chosen. What is asked to take no time at all is over at
    // once.
    readonly property real pace: root.host ? Math.min(2, Math.max(0.01, root.host.wantedMs / root.host.usualMs)) : 1

    // Whether there are shaders of ours to run.
    readonly property bool shaders: Renderer.allowed
                                    && GraphicsInfo.api !== GraphicsInfo.Unknown
                                    && GraphicsInfo.api !== GraphicsInfo.Software
                                    && GraphicsInfo.api !== GraphicsInfo.Null

    default property alias content: stage.data

    visible: host !== null
    clip: true

    function follow() {
        if (!root.lyrics) {
            return;
        }
        const times = root.lyrics.lineTimes;
        const at = root.lyrics.activeLineIndex;
        let ms = root.lyrics.wordsNowMs();
        if (at >= 0 && at < times.length) {
            ms = Math.max(ms, times[at]);
        }
        if (at + 1 < times.length) {
            ms = Math.min(ms, times[at + 1] - 1);
        }
        root.now = ms / 1000;
    }

    // How long ago, at the pace asked for, a word came: when it was sung, or,
    // where nobody knows when that is, with its line. The words of such a line
    // come together, one only just behind another.
    function since(line, word) {
        if (line.timed) {
            return (root.now - word.s) / root.pace;
        }
        return (root.now - line.s) / root.pace - word.i * Math.min(0.045, 0.22 / line.words.length);
    }

    // How long ago a line left, or how long until it does, below nothing.
    function gone(line) {
        return (root.now - line.out) / root.pace;
    }

    // Whether nothing follows a line at once: a pause does, or nothing at all.
    function rests(line) {
        return line.rest > 0 || line.next === Infinity;
    }

    // The same as gone, for a line that begins to go so long before the next
    // one is there, to be out of its way.
    function leaving(line, early) {
        return root.gone(line) + (root.rests(line) ? 0 : early);
    }

    // How strongly a word is being sung, from nothing to one: up as it starts,
    // held for as long as it is, and let go over `letting` seconds. Nothing
    // for one that is not timed, for nobody knows.
    function voiced(line, word, letting) {
        if (line === null || !line.timed) {
            return 0;
        }
        const from = (root.now - word.s) / root.pace;
        const over = (root.now - Math.max(word.e, word.s + 0.25)) / root.pace;
        return Singing.out3(from / 0.22) * (1 - Singing.io3(over / letting));
    }

    // How wide a text is in the style's type at a size of one.
    function wide(text) {
        return face.advanceWidth(text) / face.font.pixelSize;
    }

    // The type as it is now. What measures a text by itself asks for this too,
    // to be measured afresh when another is chosen.
    readonly property string typed: face.font.family + face.font.weight + face.height

    // How far its ink reaches over the line it stands on and under it, at a
    // size of one.
    function inked(text) {
        void root.typed;
        const box = face.tightBoundingRect(text);
        return { rise: -box.y / face.font.pixelSize, drop: (box.y + box.height) / face.font.pixelSize };
    }

    // The letters of words set in rows, each with where its middle is from the
    // middle of the whole: t, the letter; word, its word's place in the line;
    // j, its own in the word; and k, among all of them.
    function lettered(placed) {
        const out = [];
        for (const word of placed.words) {
            let before = 0;
            let text = "";
            Singing.pieces(word.t).forEach((letter, j) => {
                text += letter;
                const after = root.wide(text);
                out.push({ t: letter, word: word.i, j: j, k: out.length, size: placed.size,
                           x: word.x - word.w / 2 + (before + after) / 2 * placed.size, y: word.y });
                before = after;
            });
        }
        return out;
    }

    // The words set in rows: see singing.js.
    function set(words, how) {
        void root.typed;
        return Singing.set(words, root.wide, how);
    }

    Component.onCompleted: root.follow()
    onHostChanged: root.follow()

    FontMetrics {
        id: face

        font.family: root.family
        font.weight: root.weight
        font.pixelSize: 100
    }

    // With every frame the screen shows, while the song plays and the desktop
    // can be seen. The system's "less motion" is not asked: these are the
    // movement and nothing else, and each is one of many to choose from.
    FrameAnimation {
        running: root.host !== null && root.host.animationsEnabled && root.lyrics.playing
        onTriggered: root.follow()
    }

    Connections {
        target: root.lyrics
        function onPositionTold() { root.follow(); }
        function onActiveLineChanged() { root.follow(); }
        function onLinesChanged() { root.follow(); }
    }

    Item {
        id: stage

        width: root.across
        height: root.down
        scale: root.unit
        transformOrigin: Item.TopLeft
    }
}
