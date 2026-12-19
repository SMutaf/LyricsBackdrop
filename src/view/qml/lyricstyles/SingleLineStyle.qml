import QtQuick

// One line at a time, as large as the box will carry it.
//
// Nothing else is on screen, so the line is given the whole box: it is drawn
// at the size the document asks for and shrunk only as far as it has to be to
// fit. Lines swap with a short scale and fade rather than scrolling, because
// there is nothing for them to scroll past.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property string currentText: {
        if (!lyrics) {
            return "";
        }

        // Before the first timestamp there is no current line; the first one
        // waits rather than the box standing empty.
        const index = Math.max(0, lyrics.activeLineIndex);
        return index < lyrics.lines.length ? lyrics.lines[index] : "";
    }

    // What is drawn, which lags the current line by the length of the swap:
    // the old line leaves, then the new one arrives.
    property string shown: ""

    onCurrentTextChanged: {
        if (!root.host.animationsEnabled || !root.host.fadesWords || root.words.durationMs <= 0) {
            swap.stop();
            line.opacity = 1.0;
            root.shown = root.currentText;
            return;
        }

        swap.restart();
    }

    Component.onCompleted: root.shown = root.currentText

    SequentialAnimation {
        id: swap

        NumberAnimation {
            target: line
            property: "opacity"
            to: 0.0
            duration: Math.round(root.words.durationMs / 2)
            easing.type: root.host.easingType
        }

        ScriptAction {
            script: root.shown = root.currentText
        }

        NumberAnimation {
            target: line
            property: "opacity"
            to: 1.0
            duration: Math.round(root.words.durationMs / 2)
            easing.type: root.host.easingType
        }
    }

    StyledLine {
        id: line

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter
        // Sliding, it comes up into its place as it fades in.
        anchors.verticalCenterOffset: root.host.moves && root.host.movesColumn && !root.host.scalesLines
                                      ? (1.0 - opacity) * root.words.fontSizePx * 0.5 : 0

        words: root.words
        text: root.shown
        color: root.host.activeColor

        // Bold and large: this is the only thing on screen.
        weight: Math.min(900, root.words.fontWeight + 200)
        pixelSize: Math.round(root.words.fontSizePx * Math.max(1.0, root.words.activeScale * 1.6))

        fitsWidth: true
        room: root.height
        smallestPixelSize: Math.max(10, Math.round(root.words.fontSizePx * 0.6))

        // The scale rides on the same swap, so a line grows in as it fades
        // in rather than appearing at full size.
        scale: root.host.scalesLines ? (0.94 + 0.06 * opacity) : 1.0
    }
}
