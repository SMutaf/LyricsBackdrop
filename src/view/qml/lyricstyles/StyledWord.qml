import QtQuick

// One piece of text, drawn the way the document asks.
//
// The font, the edge and the colours come from the lyrics layer, so a style
// built out of these looks like the rest of the words without knowing how any
// of that was decided. The only thing it adds is a fill: the same text drawn
// twice, the second one clipped, which is what lets a word be half sung.
Item {
    id: root

    required property var words
    required property string text

    // What it is before it has been sung, and what it becomes.
    required property color restColor
    required property color fillColor

    // How much of it has been sung, from nothing to all of it.
    property real filled: 0.0

    property int pixelSize: words.fontSizePx
    property int weight: words.fontWeight

    implicitWidth: base.implicitWidth
    implicitHeight: base.implicitHeight

    width: implicitWidth
    height: implicitHeight

    // A second copy of the words behind the first, offset by a pixel or two.
    // A blur would be recomputed on every frame; this is drawn once and
    // cached by the scene graph.
    Text {
        x: root.words.shadowOffsetPx
        y: root.words.shadowOffsetPx

        visible: root.words.textEffect === "shadow" && root.words.shadowOffsetPx > 0
                 && root.words.shadowOpacity > 0
        opacity: root.words.shadowOpacity

        text: base.text
        font: base.font
        color: root.words.shadowColor
    }

    Text {
        id: base

        objectName: "lineLabel"

        text: root.text
        color: root.restColor

        // An outline is drawn around the words instead of behind them, which
        // is what carries a light colour over a light wallpaper.
        style: root.words.textEffect === "outline" ? Text.Outline : Text.Normal
        styleColor: Qt.rgba(root.words.shadowColor.r,
                            root.words.shadowColor.g,
                            root.words.shadowColor.b,
                            root.words.shadowOpacity)

        font.family: root.words.fontFamily === ""
                     ? Qt.application.font.family
                     : root.words.fontFamily
        font.pixelSize: root.pixelSize
        font.weight: root.weight
    }

    // The sung part: the same text again, clipped to how much of it has been
    // sung, so the colour crosses the word rather than switching at its end.
    Item {
        width: Math.max(0, Math.min(1, root.filled)) * base.width
        height: base.height

        clip: true
        visible: root.filled > 0.0

        Text {
            text: base.text
            font: base.font
            color: root.fillColor

            style: base.style
            styleColor: base.styleColor
        }
    }
}
