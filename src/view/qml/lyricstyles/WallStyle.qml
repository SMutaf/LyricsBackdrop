import QtQuick
import "linestyle.js" as LineStyle

// Four lines at a time as one justified block filling the box: the line
// being sung lit in the accent, the ones already sung half bright, the ones
// to come faint. Nothing moves; when a line starts only the brightness
// changes, and the block is set afresh every four lines.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property int first: Math.floor(Math.max(0, root.index) / 4) * 4

    function tone(colour, alpha) {
        return Qt.rgba(colour.r, colour.g, colour.b, alpha).toString();
    }

    readonly property string markup: {
        if (!root.lyrics || root.index < 0) {
            return "";
        }
        const faint = Math.max(0.15, root.words.inactiveOpacity * 0.4);
        const parts = [];
        for (let i = root.first; i < root.first + 4; ++i) {
            const line = LineStyle.lineAt(root.lyrics, i);
            if (line === "") {
                break;
            }
            const colour = i === root.index ? root.tone(root.host.accentColor, 1.0)
                           : root.tone(root.words.inactiveColor, i < root.index ? 0.6 : faint);
            parts.push("<font color=\"" + colour + "\">" + LineStyle.escaped(line) + "</font>");
        }
        return parts.join(" ");
    }

    onFirstChanged: {
        if (root.host.animationsEnabled) {
            refresh.restart();
        }
    }

    Text {
        id: block
        objectName: "lineLabel"

        anchors.fill: parent
        text: root.markup
        textFormat: Text.StyledText
        wrapMode: Text.WordWrap
        fontSizeMode: Text.Fit
        minimumPixelSize: 8
        font.pixelSize: Math.max(8, Math.round(root.height * 0.3))
        font.family: root.words.fontFamily !== "" ? root.words.fontFamily : "Oswald"
        font.weight: Font.Bold
        font.capitalization: Font.AllUppercase
        lineHeight: 0.95
        horizontalAlignment: Text.AlignJustify
        verticalAlignment: Text.AlignVCenter
        style: root.words.textEffect === "outline" ? Text.Outline
               : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
        styleColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                            root.words.shadowColor.b, root.words.shadowOpacity)
    }

    NumberAnimation {
        id: refresh
        target: block
        property: "opacity"
        from: 0
        to: 1
        duration: 300
    }
}
