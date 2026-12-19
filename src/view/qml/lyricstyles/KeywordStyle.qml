import QtQuick
import "linestyle.js" as LineStyle

// The longest word of the line set huge in the accent, with the whole line
// small and plain above it. The big word gives the line its weight without
// claiming to be the one being sung; the small line is what is read.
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
    readonly property int align: root.words.textAlignment === "left" ? Text.AlignLeft
                                 : (root.words.textAlignment === "right" ? Text.AlignRight : Text.AlignHCenter)
    readonly property int edge: root.words.textEffect === "outline" ? Text.Outline
                                : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
    readonly property color edgeColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                               root.words.shadowColor.b, root.words.shadowOpacity)

    readonly property int smallBase: Math.max(12, Math.round(root.host.lineHeight * 0.6))

    FontMetrics {
        id: measure
        font.family: small.font.family
        font.weight: Font.DemiBold
        font.pixelSize: root.smallBase
    }

    // The line above the word gets what the word leaves of the box, less
    // the gap between them: at the size asked for, two rows of it in a
    // short box pushed the word out past the foot.
    readonly property int smallPx: LineStyle.fitSize(measure, root.currentText, root.smallBase,
                                                     {width: root.width, height: root.height * 0.34, rows: 2,
                                                      smallest: 8})

    onIndexChanged: {
        if (root.host.moves) {
            punch.restart();
        }
    }

    Column {
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        spacing: small.font.pixelSize * 0.3

        Text {
            id: small
            objectName: "lineLabel"

            width: parent.width
            text: root.currentText
            color: root.host.activeColor
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
            font.pixelSize: root.smallPx
            font.family: root.words.fontFamily !== "" ? root.words.fontFamily : Qt.application.font.family
            font.weight: Font.DemiBold
            horizontalAlignment: root.align
            style: root.edge
            styleColor: root.edgeColor
        }

        Text {
            id: big
            objectName: "lineLabel"

            width: parent.width
            height: root.height * 0.62
            text: LineStyle.longestWord(root.currentText)
            color: root.host.accentColor
            fontSizeMode: Text.Fit
            minimumPixelSize: 8
            font.pixelSize: Math.max(8, Math.round(height * 1.2))
            font.family: root.family
            font.weight: Font.Bold
            font.capitalization: Font.AllUppercase
            horizontalAlignment: root.align
            verticalAlignment: Text.AlignVCenter
            style: root.edge
            styleColor: root.edgeColor
        }
    }

    NumberAnimation {
        id: punch
        target: big
        property: "scale"
        from: 1.05
        to: 1.0
        duration: root.host.timed(90)
        easing.type: Easing.OutCubic
    }
}
