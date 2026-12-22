import QtQuick
import QtQuick.Effects

// The line being sung as a film's subtitle: at the foot of the box, centred,
// on a dark band that hugs the words, no more than two rows.
//
// Set the way subtitles are set. A line that needs two rows is broken where
// the two come out nearest the same length, the lower one a little longer
// if anything, so the pair sits on the screen as a block rather than a full
// row with a word under it. The band has a faint light rim, so it still
// reads as a band on a dark wallpaper.
//
// Subtitles cut rather than travel, but never to nothing: the new line
// comes up on its own band as the old one goes, in about a tenth of a
// second, so the change is neither a flash nor a blink of empty screen.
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

    readonly property int pixelSize: root.words ? Math.round(root.words.fontSizePx * root.words.activeScale) : 20
    readonly property real pad: root.pixelSize * 0.35
    readonly property real widest: root.width - root.pad * 4
    // A film card darkens its own picture where the words are, and wants them
    // on it with nothing under them but their own soft shadow.
    readonly property bool plated: !root.words || root.words.captionPlate !== false

    FontMetrics {
        id: measure

        font.family: root.words.fontFamily === "" ? Qt.application.font.family : root.words.fontFamily
        font.pixelSize: root.pixelSize
        font.weight: root.words.fontWeight
    }

    // The line as it is to be shown: whole if it fits on one row, otherwise
    // broken at the space that leaves the two rows most nearly even, the
    // lower never the shorter by more than a word.
    function broken(text) {
        if (text === "" || measure.advanceWidth(text) <= root.widest) {
            return text;
        }
        const parts = text.split(" ");
        let best = -1;
        let bestScore = Infinity;
        for (let k = 1; k < parts.length; ++k) {
            const top = measure.advanceWidth(parts.slice(0, k).join(" "));
            const bottom = measure.advanceWidth(parts.slice(k).join(" "));
            // A top row longer than the bottom is allowed, but costs more.
            const score = Math.abs(top - bottom) + (top > bottom ? (top - bottom) * 0.5 : 0);
            if (score < bestScore) {
                bestScore = score;
                best = k;
            }
        }
        return best < 0 ? text : parts.slice(0, best).join(" ") + "\n" + parts.slice(best).join(" ");
    }

    // Two captions take turns: the one showing and the one coming.
    property int front: 0

    onCurrentTextChanged: show()
    Component.onCompleted: {
        first.text = root.broken(root.currentText);
        first.opacity = 1;
    }

    function show() {
        const coming = root.front === 0 ? second : first;
        const going = root.front === 0 ? first : second;
        coming.text = root.broken(root.currentText);
        root.front = 1 - root.front;

        // Nothing moves here: one caption fades over the other, which is
        // as well with less motion asked for.
        if (!root.host.animationsEnabled || root.words.durationMs <= 0) {
            swap.stop();
            coming.opacity = 1;
            going.opacity = 0;
            return;
        }
        inAnimation.target = coming;
        outAnimation.target = going;
        swap.restart();
    }

    ParallelAnimation {
        id: swap

        NumberAnimation { id: inAnimation; property: "opacity"; to: 1; duration: root.host.timed(120); easing.type: Easing.OutCubic }
        NumberAnimation { id: outAnimation; property: "opacity"; to: 0; duration: root.host.timed(90); easing.type: Easing.InCubic }
    }

    // The size a caption is set at: the size asked for, or less when its
    // two rows, the panel round them and the longest of them would not fit
    // in the box -- a box dragged small cut the panel off at the top, and a
    // long word ran out past its side.
    function fittedSize(text) {
        const base = root.pixelSize;
        if (text === "" || root.width <= 0 || root.height <= 0) {
            return base;
        }
        const rows = text.split("\n");
        let widest = 0;
        for (const row of rows) {
            widest = Math.max(widest, measure.advanceWidth(row));
        }
        // The panel's padding grows with the type, so it is counted in.
        const across = root.width / Math.max(1, widest + base * 1.4);
        const down = root.height / Math.max(1, rows.length * measure.height * 1.08 + base * 0.7);
        return Math.max(10, Math.floor(base * Math.min(1, across, down)));
    }

    component Caption: Item {
        id: caption

        property string text: ""
        readonly property int size: root.fittedSize(caption.text)
        readonly property real pad: caption.size * 0.35

        opacity: 0
        visible: opacity > 0.001 && caption.text !== ""

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        width: Math.min(root.width, label.contentWidth + caption.pad * 4)
        height: Math.min(root.height, label.contentHeight + caption.pad * 2)

        Rectangle {
            anchors.fill: parent
            visible: root.plated
            radius: caption.size * 0.2
            color: Qt.rgba(0.02, 0.02, 0.03, 0.66)
            border.width: Math.max(1, Math.round(caption.size / 40))
            border.color: Qt.rgba(1, 1, 1, 0.14)
        }

        Text {
            id: label
            objectName: "lineLabel"

            anchors.centerIn: parent
            width: Math.max(1, root.width - caption.pad * 4)

            text: caption.text
            // On its dark plate, light whatever the ink: a card of paper
            // writes in a dark one, which the plate would swallow.
            color: root.host.activeColor.hslLightness < 0.45 ? "#f5f5f5" : root.host.activeColor
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
            lineHeight: 1.08

            font.family: measure.font.family
            font.pixelSize: caption.size
            font.weight: root.words.fontWeight

            layer.enabled: !root.plated
            layer.effect: MultiEffect {
                autoPaddingEnabled: true
                shadowEnabled: true
                shadowColor: "#0a0508"
                shadowOpacity: 0.85
                shadowBlur: 0.5
                blurMax: Math.max(8, Math.min(64, Math.round(caption.size * 0.6)))
                shadowVerticalOffset: Math.max(1, Math.round(caption.size * 0.04))
            }
        }
    }

    Caption { id: first }
    Caption { id: second }
}
