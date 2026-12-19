import QtQuick
import "linestyle.js" as LineStyle

// The line being sung, solid and large, with the next one waiting under it
// as an outline only. When a line starts, the solid one is drawn in from the
// left in a quick sweep, so the eye goes from what is coming to what is here.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property string nextText: LineStyle.lineAt(root.lyrics, root.index + 1)
    readonly property string family: root.words.fontFamily !== "" ? root.words.fontFamily : "Archivo Black"

    // How much of the current line is drawn, from the left.
    property real reveal: 1.0

    onIndexChanged: {
        if (root.host.moves) {
            sweep.restart();
        } else {
            root.reveal = 1.0;
        }
    }

    Column {
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        spacing: root.height * 0.04

        Item {
            width: parent.width
            height: root.height * 0.58

            Item {
                width: parent.width * root.reveal
                height: parent.height
                clip: true

                Text {
                    id: ghostLine
                    objectName: "lineLabel"

                    width: root.width
                    height: root.height * 0.58
                    text: root.currentText
                    color: root.host.activeColor
                    wrapMode: Text.WordWrap
                    maximumLineCount: 3
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 8
                    // No larger than lets the longest word fit across: the text's
                    // fitting only breaks between words, so a word wider than the
                    // box ran out past its side.
                    TextMetrics {
                        id: ghostLineWidest
                        text: LineStyle.longestPiece(root.currentText)
                        font.family: ghostLine.font.family
                        font.weight: ghostLine.font.weight
                        font.capitalization: ghostLine.font.capitalization
                        font.letterSpacing: ghostLine.font.letterSpacing
                        font.pixelSize: 100
                    }
                    font.pixelSize: LineStyle.wordCap(Math.max(8, Math.round(height * 0.5)), ghostLineWidest.advanceWidth, width)
                    font.family: root.family
                    font.capitalization: Font.AllUppercase
                    lineHeight: 1.02
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    style: root.words.textEffect === "outline" ? Text.Outline
                           : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
                    styleColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                        root.words.shadowColor.b, root.words.shadowOpacity)
                }
            }
        }

        OutlineText {
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width * 0.86
            height: root.height * 0.24
            visible: root.nextText !== ""

            text: root.nextText
            color: Qt.rgba(root.words.inactiveColor.r, root.words.inactiveColor.g,
                           root.words.inactiveColor.b, Math.max(0.35, root.words.inactiveOpacity))
            family: root.family
            rows: 2
        }
    }

    NumberAnimation {
        id: sweep
        target: root
        property: "reveal"
        from: 0
        to: 1
        duration: root.host.timed(380)
        easing.type: Easing.OutCubic
    }
}
