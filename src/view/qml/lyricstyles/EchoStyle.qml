import QtQuick
import "linestyle.js" as LineStyle

// The line set large with fading echoes of it trailing below, the first in
// the words' colour and the rest in the accent. When a line starts the
// echoes catch up one after another, a short ripple, and then all is still.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property string family: root.words.fontFamily !== "" ? root.words.fontFamily : "Oswald"
    readonly property var strengths: [0.45, 0.28, 0.17, 0.1]

    Repeater {
        model: root.strengths.length

        Text {
            id: echo

            required property int index
            property string shown: root.currentText

            y: main.y + (echo.index + 1) * main.fontInfo.pixelSize * 0.16
            width: main.width
            visible: root.host.moves || echo.index < 2
            text: echo.shown
            opacity: root.strengths[echo.index]
            color: echo.index === 0 ? root.host.activeColor : root.host.accentColor
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            font.family: root.family
            font.weight: Font.Bold
            font.pixelSize: main.fontInfo.pixelSize
            font.capitalization: Font.AllUppercase
            lineHeight: 0.92
            horizontalAlignment: Text.AlignHCenter

            Timer {
                id: catchUp
                interval: root.host.timed((echo.index + 1) * 45)
                onTriggered: echo.shown = root.currentText
            }

            Connections {
                target: root
                function onCurrentTextChanged() {
                    if (root.host.moves) {
                        catchUp.restart();
                    } else {
                        echo.shown = root.currentText;
                    }
                }
            }
        }
    }

    Text {
        id: main
        objectName: "lineLabel"

        y: root.height * 0.08
        width: root.width
        height: root.height * 0.5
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
            id: mainWidest
            text: LineStyle.longestPiece(root.currentText)
            font.family: main.font.family
            font.weight: main.font.weight
            font.capitalization: main.font.capitalization
            font.letterSpacing: main.font.letterSpacing
            font.pixelSize: 100
        }
        font.pixelSize: LineStyle.wordCap(Math.max(8, Math.round(height * 0.6)), mainWidest.advanceWidth, width)
        font.family: root.family
        font.weight: Font.Bold
        font.capitalization: Font.AllUppercase
        lineHeight: 0.92
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignTop
        style: root.words.textEffect === "outline" ? Text.Outline
               : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
        styleColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                            root.words.shadowColor.b, root.words.shadowOpacity)
    }
}
