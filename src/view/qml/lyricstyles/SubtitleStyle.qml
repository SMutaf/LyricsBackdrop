import QtQuick

// The line being sung as a film's subtitle: at the foot of the box, centred,
// on a dark band that hugs the words, no more than two rows.
//
// Subtitles cut rather than travel: the old line goes and the new one is
// there, with only a short fade either side so the change is not a flash.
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

    property string shown: ""

    // However long the document asks a change to take, a subtitle's is short.
    readonly property int half: root.words ? Math.min(140, Math.round(root.words.durationMs / 4)) : 0

    onCurrentTextChanged: {
        if (!root.host.animationsEnabled || root.half <= 0) {
            root.shown = root.currentText;
            return;
        }
        cut.restart();
    }

    Component.onCompleted: root.shown = root.currentText

    SequentialAnimation {
        id: cut

        NumberAnimation { target: caption; property: "opacity"; to: 0.0; duration: root.half }
        ScriptAction { script: root.shown = root.currentText }
        NumberAnimation { target: caption; property: "opacity"; to: 1.0; duration: root.half }
    }

    Item {
        id: caption

        readonly property real pad: root.words.fontSizePx * 0.32

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        width: Math.min(root.width, text.contentWidth + pad * 2.4)
        height: text.contentHeight + pad * 1.2
        visible: root.shown !== ""

        Rectangle {
            anchors.fill: parent
            radius: caption.pad * 0.4
            color: Qt.rgba(0, 0, 0, 0.62)
        }

        Text {
            id: text
            objectName: "lineLabel"

            anchors.centerIn: parent
            width: root.width - caption.pad * 2.4

            text: root.shown
            // On its dark plate, light whatever the ink: a card of paper
            // writes in a dark one, which the plate would swallow.
            color: root.host.activeColor.hslLightness < 0.45 ? "#f5f5f5" : root.host.activeColor
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight

            font.family: root.words.fontFamily === "" ? Qt.application.font.family : root.words.fontFamily
            font.pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)
            font.weight: root.words.fontWeight
        }
    }
}
