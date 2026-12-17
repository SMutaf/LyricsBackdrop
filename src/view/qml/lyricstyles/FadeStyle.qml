import QtQuick
import QtQuick.Effects

// One line at a time, arriving out of a blur and leaving in a fade.
//
// The blur is only on the way in: it is drawn for the length of the
// transition and then switched off entirely, so a line that has arrived is
// plain text again and costs nothing to leave on screen.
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

        const index = Math.max(0, lyrics.activeLineIndex);
        return index < lyrics.lines.length ? lyrics.lines[index] : "";
    }

    property string shown: ""
    property real softness: 0.0

    onCurrentTextChanged: {
        if (!root.host.animationsEnabled || root.words.durationMs <= 0) {
            root.shown = root.currentText;
            root.softness = 0.0;
            return;
        }

        arrive.restart();
    }

    Component.onCompleted: root.shown = root.currentText

    SequentialAnimation {
        id: arrive

        // Out, then in: the line that was there leaves before the next one
        // is drawn, which is what keeps two lines from crossing.
        ParallelAnimation {
            NumberAnimation {
                target: line
                property: "opacity"
                to: 0.0
                duration: Math.round(root.words.durationMs * 0.4)
                easing.type: Easing.InQuad
            }
            NumberAnimation {
                target: root
                property: "softness"
                to: 1.0
                duration: Math.round(root.words.durationMs * 0.4)
                easing.type: Easing.InQuad
            }
        }

        ScriptAction {
            script: root.shown = root.currentText
        }

        ParallelAnimation {
            NumberAnimation {
                target: line
                property: "opacity"
                to: 1.0
                duration: root.words.durationMs
                easing.type: root.host.easingType
            }
            NumberAnimation {
                target: root
                property: "softness"
                to: 0.0
                duration: root.words.durationMs
                easing.type: root.host.easingType
            }
        }
    }

    StyledLine {
        id: line

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter

        words: root.words
        text: root.shown
        color: root.host.activeColor

        pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)
        room: root.height

        // Hidden while the blur is drawing it instead, so the words are
        // never drawn twice over each other.
        visible: root.softness <= 0.001
    }

    MultiEffect {
        anchors.fill: line

        source: line
        visible: root.softness > 0.001

        blurEnabled: true
        blur: root.softness
        blurMax: 32

        opacity: line.opacity
    }
}
