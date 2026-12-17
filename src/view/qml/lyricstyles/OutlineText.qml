import QtQuick
import "linestyle.js" as LineStyle

// Words drawn as their edge alone, hollow, with the wallpaper showing
// through them (text_outline.frag). Where nothing can run the shader they are
// drawn filled and faint instead.
Item {
    id: outline

    property string text
    property color color: "white"
    property real strokePx: 1.5
    property string family: "Archivo Black"
    property int weight: Font.Normal
    property int alignment: Text.AlignHCenter
    property int rows: 1

    // Room round the words for the edge to be drawn in.
    readonly property real pad: Math.ceil(outline.strokePx) + 2

    readonly property bool shaded: GraphicsInfo.api !== GraphicsInfo.Software
                                   && effect.status !== ShaderEffect.Error

    Text {
        id: label
        objectName: "lineLabel"

        anchors.fill: parent
        text: outline.text
        color: outline.shaded ? "white" : outline.color
        opacity: outline.shaded ? 1.0 : 0.45

        wrapMode: Text.WordWrap
        maximumLineCount: outline.rows
        fontSizeMode: Text.Fit
        minimumPixelSize: 8
        // No larger than lets the longest word fit across: the text's
        // fitting only breaks between words, so a word wider than the
        // box ran out past its side.
        TextMetrics {
            id: labelWidest
            text: LineStyle.longestPiece(outline.text)
            font.family: label.font.family
            font.weight: label.font.weight
            font.capitalization: label.font.capitalization
            font.letterSpacing: label.font.letterSpacing
            font.pixelSize: 100
        }
        font.pixelSize: LineStyle.wordCap(Math.max(8, Math.round(height * 0.9)), labelWidest.advanceWidth, width)
        font.family: outline.family
        font.weight: outline.weight
        font.capitalization: Font.AllUppercase
        horizontalAlignment: outline.alignment
        verticalAlignment: Text.AlignVCenter
    }

    ShaderEffectSource {
        id: words
        sourceItem: label
        sourceRect: Qt.rect(-outline.pad, -outline.pad, outline.width + outline.pad * 2,
                            outline.height + outline.pad * 2)
        hideSource: outline.shaded
        visible: false
    }

    ShaderEffect {
        id: effect

        x: -outline.pad
        y: -outline.pad
        width: outline.width + outline.pad * 2
        height: outline.height + outline.pad * 2
        visible: outline.shaded

        property var mask: words
        property color colour: outline.color
        property size texel: Qt.size(1 / Math.max(1, effect.width), 1 / Math.max(1, effect.height))
        property real widthPx: outline.strokePx

        fragmentShader: "qrc:/lw/view/text_outline.frag.qsb"
    }
}
