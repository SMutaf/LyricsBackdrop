import QtQuick

// The line being sung, filled in as it is sung, with the next one under it.
//
// Each word changes colour as it arrives rather than the whole line changing
// at once, which is what lets somebody sing along with it. Where the file
// says when each word is sung, that is followed; where it does not, the
// timing is worked out from the room the line has.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    // Where the song is, asked once a frame rather than sent sixty times a
    // second. It stands still with everything else when nothing is playing.
    property real nowMs: 0

    // Right the moment it is created rather than at the first frame: a
    // style built while a song is halfway through a line starts halfway
    // through the line.
    Component.onCompleted: root.nowMs = root.lyrics.positionNowMs()

    FrameAnimation {
        running: root.host !== null && root.host.animationsEnabled && root.lyrics.playing
        onTriggered: root.nowMs = root.lyrics.positionNowMs()
    }

    // A line arriving, a pause or a seek has to be right at once rather than
    // at the next frame.
    Connections {
        target: root.lyrics

        function onActiveLineChanged() {
            root.nowMs = root.lyrics.positionNowMs();
        }

        function onPlaybackChanged() {
            root.nowMs = root.lyrics.positionNowMs();
        }
    }

    // The current line with each word coloured for whether it has been sung.
    // Markup rather than one item per word, so that the line wraps and is
    // aligned exactly as every other line of words in this application is.
    readonly property string filledLine: {
        if (!lyrics) {
            return "";
        }

        const sung = colorOf(root.host.activeColor);
        const waiting = colorOf(root.words.inactiveColor);

        let markup = "";
        for (const word of lyrics.activeWords) {
            const color = root.nowMs >= word.startMs ? sung : waiting;
            markup += "<font color=\"" + color + "\">" + escaped(word.text) + "</font> ";
        }

        return markup;
    }

    // As #rrggbb, worked out rather than cut from the colour's own text:
    // that text drops its alpha when the colour is opaque, and cutting it
    // as though it had one turned a dark ink into a nearly clear one.
    function colorOf(color) {
        function hex(part) {
            const value = Math.max(0, Math.min(255, Math.round(part * 255)));
            return (value < 16 ? "0" : "") + value.toString(16);
        }
        return "#" + hex(color.r) + hex(color.g) + hex(color.b);
    }

    // The words are somebody's lyrics, not markup: a line with an ampersand
    // or an angle bracket in it is a line, not a broken tag.
    function escaped(text) {
        return text.replace(/&/g, "&amp;").replace(/</g, "&lt;").replace(/>/g, "&gt;");
    }

    readonly property string currentText: {
        if (!lyrics || lyrics.activeLineIndex < 0
                || lyrics.activeLineIndex >= lyrics.lines.length) {
            return "";
        }
        return lyrics.lines[lyrics.activeLineIndex];
    }

    readonly property string nextText: {
        if (!lyrics) {
            return "";
        }
        const next = lyrics.activeLineIndex + 1;
        return next > 0 && next < lyrics.lines.length ? lyrics.lines[next] : "";
    }

    Column {
        id: lines

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter

        // Two lines taller than the box -- in a short card -- are set
        // smaller together, rather than the lower one losing its tails.
        scale: lines.height > root.height && lines.height > 0 ? root.height / lines.height : 1.0

        spacing: root.words ? root.words.lineSpacingPx : 0

        StyledLine {
            width: parent.width
            visible: root.currentText !== ""

            words: root.words
            text: root.currentText
            markup: root.filledLine

            pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)
        }

        // And what is coming, so the next line is never a surprise.
        StyledLine {
            width: parent.width

            visible: root.nextText !== ""
            opacity: root.words.inactiveOpacity

            words: root.words
            text: root.nextText
            color: root.words.inactiveColor

            pixelSize: Math.round(root.words.fontSizePx * root.words.inactiveScale)
        }
    }
}
