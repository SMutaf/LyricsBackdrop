import QtQuick
import "linestyle.js" as LineStyle

// The words up the side of the box, read from the bottom: the line being
// sung in the column at the edge, the two before it in columns beside it,
// fainter. When a line starts the columns are pushed along by one.
//
// Anchored to the right of the screen and narrowed, it leaves the middle of
// the desktop and the icons alone.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property real column: Math.min(root.width / 3, Math.max(root.host.lineHeight * 1.6, 40))
    readonly property string family: root.words.fontFamily !== "" ? root.words.fontFamily : "Oswald"
    readonly property int edge: root.words.textEffect === "outline" ? Text.Outline
                                : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
    readonly property color edgeColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                               root.words.shadowColor.b, root.words.shadowOpacity)

    onIndexChanged: {
        if (root.host.moves) {
            push.restart();
        }
    }

    Item {
        id: rail

        anchors.fill: parent
        transform: Translate { id: shift }

        Repeater {
            model: 3

            Item {
                id: slot

                required property int index
                readonly property string line: LineStyle.lineAt(root.lyrics, root.index - slot.index)

                x: root.width - (slot.index + 1) * root.column * 1.06
                width: root.column
                height: root.height
                visible: slot.line !== ""
                opacity: slot.index === 0 ? 1.0
                         : root.words.inactiveOpacity * (slot.index === 1 ? 1.0 : 0.35)

                Text {
                    objectName: "lineLabel"

                    anchors.centerIn: parent
                    width: slot.height * 0.96
                    height: slot.width * 0.86
                    rotation: -90

                    text: slot.line
                    color: slot.index === 0 ? root.host.activeColor : root.words.inactiveColor
                    // Broken over rows down the column when the box is too
                    // short for the line on one, even at the smallest size,
                    // rather than running out past the top of the box; and
                    // no larger than lets its longest word fit along it.
                    wrapMode: Text.WordWrap
                    elide: Text.ElideRight
                    fontSizeMode: Text.Fit
                    minimumPixelSize: Math.min(8, font.pixelSize)

                    TextMetrics {
                        id: widest
                        text: LineStyle.longestPiece(slot.line)
                        font.family: root.family
                        font.weight: Font.DemiBold
                        font.capitalization: Font.AllUppercase
                        font.pixelSize: 100
                    }
                    // The letters are a pixel apart at every size, so that
                    // pixel a letter is taken off the room rather than
                    // scaled with them.
                    font.pixelSize: LineStyle.wordCap(Math.max(8, Math.round(height * 1.25)), widest.advanceWidth,
                                                      width - widest.text.length)
                    font.family: root.family
                    font.weight: Font.DemiBold
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: 1
                    horizontalAlignment: Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter
                    style: root.edge
                    styleColor: root.edgeColor
                }
            }
        }
    }

    NumberAnimation {
        id: push
        target: shift
        property: "x"
        from: root.column * 1.06
        to: 0
        duration: Math.max(250, root.words.durationMs)
        easing.type: root.host.easingType
    }
}
