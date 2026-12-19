import QtQuick
import "linestyle.js" as LineStyle

// A film's title card: the line in spaced capitals of a fine serif between
// two thin rules, fading slowly in as the last one fades out, and drifting a
// touch larger while it stays. The calmest of the line styles.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property real baseSize: Math.max(12, Math.round(root.host.lineHeight * 0.9))

    FontMetrics {
        id: measure
        font.family: root.words.fontFamily !== "" ? root.words.fontFamily : "Playfair Display"
        font.weight: Font.Medium
        font.capitalization: Font.AllUppercase
        font.letterSpacing: root.baseSize * 0.18
        font.pixelSize: root.baseSize
    }

    // The size the card is set at. The text's own fitting shrinks a card to
    // its rows but never for a word wider than the band, which in a narrow
    // box ran out past its sides; nor did it take the spacing between the
    // letters down with the letters.
    function sizeFor(text) {
        return LineStyle.fitSize(measure, text, root.baseSize,
                                 {width: band.width * 0.9, height: band.height * 0.8, rows: 3,
                                  lineHeight: 1.3, smallest: 8});
    }

    // Two cards that take turns, so that one can fade in while the other
    // fades out.
    property string first: ""
    property string second: ""
    property bool showsFirst: true

    Component.onCompleted: root.first = root.currentText

    onCurrentTextChanged: {
        if (!root.host.animationsEnabled) {
            root.first = root.currentText;
            root.showsFirst = true;
            return;
        }
        if (root.showsFirst) {
            root.second = root.currentText;
        } else {
            root.first = root.currentText;
        }
        root.showsFirst = !root.showsFirst;
        if (root.host.moves) {
            drift.restart();
        }
    }

    Item {
        id: band

        anchors.centerIn: parent
        width: parent.width
        height: Math.min(parent.height, Math.max(root.host.lineHeight * 3.2, parent.height * 0.5))
        visible: root.currentText !== ""

        Rectangle {
            width: parent.width
            height: 1
            color: root.host.accentColor
        }

        Rectangle {
            y: parent.height - 1
            width: parent.width
            height: 1
            color: root.host.accentColor
        }

        Item {
            id: cards

            anchors.fill: parent

            Repeater {
                model: 2

                Text {
                    objectName: "lineLabel"

                    required property int index
                    readonly property bool shown: (index === 0) === root.showsFirst
                    readonly property int size: root.sizeFor(text)

                    anchors.centerIn: parent
                    width: band.width * 0.9
                    height: band.height * 0.8
                    text: index === 0 ? root.first : root.second
                    opacity: shown ? 1.0 : 0.0
                    color: root.host.activeColor
                    wrapMode: Text.WordWrap
                    maximumLineCount: 3
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 8
                    font.pixelSize: size
                    font.family: root.words.fontFamily !== "" ? root.words.fontFamily : "Playfair Display"
                    font.weight: Font.Medium
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: size * 0.18
                    lineHeight: 1.3
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    style: root.words.textEffect === "outline" ? Text.Outline
                           : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
                    styleColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                        root.words.shadowColor.b, root.words.shadowOpacity)

                    Behavior on opacity {
                        enabled: root.host.animationsEnabled
                        NumberAnimation { duration: root.host.timed(500) }
                    }
                }
            }
        }
    }

    NumberAnimation {
        id: drift
        target: cards
        property: "scale"
        from: 1.0
        to: 1.02
        duration: 6000
    }
}
