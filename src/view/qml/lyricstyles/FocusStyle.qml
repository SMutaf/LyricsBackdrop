import QtQuick
import QtQuick.Effects

// One line at a time, changed the way a camera pulls focus from one thing to
// another: the line that was sung drifts out of focus, growing a touch as it
// goes, while the next comes up out of the blur into sharpness in the same
// place. Both are on screen for the length of the pull, so it is a cross
// from one to the other, not a gap.
//
// Two layers take turns. Neither is drawn through the blur once it is sharp
// or gone, so a line that has arrived costs no more than plain text.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property string currentText: {
        if (!root.lyrics) {
            return "";
        }
        const index = Math.max(0, root.lyrics.activeLineIndex);
        return index < root.lyrics.lines.length ? root.lyrics.lines[index] : "";
    }

    // Which layer holds the line being sung.
    property int front: 0

    onCurrentTextChanged: {
        const incoming = root.front === 0 ? second : first;
        const outgoing = root.front === 0 ? first : second;
        incoming.text = root.currentText;

        if (!root.host.animationsEnabled || root.words.durationMs <= 0) {
            incoming.settle(true);
            outgoing.settle(false);
        } else {
            incoming.arrive();
            outgoing.leave();
        }
        root.front = 1 - root.front;
    }

    Component.onCompleted: {
        first.text = root.currentText;
        first.settle(true);
        second.settle(false);
    }

    component Layer: Item {
        id: pane

        property string text: ""
        property real softness: 0

        function settle(shown) {
            motion.stop();
            pane.opacity = shown ? 1 : 0;
            pane.softness = 0;
            pane.scale = 1;
        }

        function arrive() {
            motion.stop();
            pane.opacity = 0;
            pane.softness = 1;
            pane.scale = 0.96;
            motion.toOpacity = 1;
            motion.toSoftness = 0;
            motion.toScale = 1;
            motion.start();
        }

        function leave() {
            motion.stop();
            motion.toOpacity = 0;
            motion.toSoftness = 1;
            motion.toScale = 1.06;
            motion.start();
        }

        anchors.fill: parent

        ParallelAnimation {
            id: motion

            property real toOpacity: 1
            property real toSoftness: 0
            property real toScale: 1

            NumberAnimation { target: pane; property: "opacity"; to: motion.toOpacity; duration: root.words.durationMs; easing.type: Easing.InOutQuad }
            NumberAnimation { target: pane; property: "softness"; to: motion.toSoftness; duration: root.words.durationMs; easing.type: root.host.easingType }
            NumberAnimation { target: pane; property: "scale"; to: motion.toScale; duration: root.words.durationMs; easing.type: root.host.easingType }
        }

        StyledLine {
            id: line

            width: parent.width
            anchors.verticalCenter: parent.verticalCenter
            words: root.words
            text: pane.text
            color: root.host.activeColor
            pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale * 1.2)
            room: root.height

            layer.enabled: pane.softness > 0.01 && pane.opacity > 0.01
            layer.effect: MultiEffect {
                blurEnabled: true
                blur: pane.softness
                blurMax: 40
            }
        }
    }

    Layer { id: first }
    Layer { id: second }
}
