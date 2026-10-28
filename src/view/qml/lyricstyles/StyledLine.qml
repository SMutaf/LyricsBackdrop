import QtQuick

// A line of words, drawn the way the document asks.
//
// Font, alignment, wrapping and the edge all come from the lyrics layer, so a
// style built out of these looks like the rest of the words without knowing
// how any of it was decided. What a style adds is the text and the colour,
// and, where it wants to pick words out, markup instead of plain text.
Item {
    id: root

    required property var words
    required property string text

    // Markup drawn in place of the text when it is not empty, for a style
    // that colours one word differently from the next. The plain text is
    // still what the shadow behind it is drawn from.
    property string markup: ""

    property color color: words.activeColor
    property int pixelSize: words.fontSizePx
    property int weight: words.fontWeight
    property int rows: words.maxWrappedRows

    // For a style that wants one line as large as it will go: the text is
    // shrunk to fit the width rather than wrapped or cut.
    property bool fitsWidth: false
    property int smallestPixelSize: 10

    // What the words ended up being drawn in, for a style that has to
    // measure them to put something beside them.
    readonly property alias font: label.font

    implicitWidth: label.implicitWidth
    implicitHeight: label.implicitHeight

    height: label.height

    // A second copy of the words behind the first, offset by a pixel or two.
    // A blur would be recomputed on every frame; this is drawn once and
    // cached by the scene graph.
    Text {
        objectName: "lineShadow"

        x: root.words.shadowOffsetPx
        y: root.words.shadowOffsetPx
        width: label.width

        visible: root.words.textEffect === "shadow" && root.words.shadowOffsetPx > 0
                 && root.words.shadowOpacity > 0
        opacity: root.words.shadowOpacity

        text: label.text
        textFormat: label.textFormat
        font: label.font
        color: root.words.shadowColor

        horizontalAlignment: label.horizontalAlignment
        wrapMode: label.wrapMode
        maximumLineCount: label.maximumLineCount
        elide: label.elide
    }

    Text {
        id: label

        objectName: "lineLabel"

        width: parent.width

        text: root.markup === "" ? root.text : root.markup
        textFormat: root.markup === "" ? Text.PlainText : Text.StyledText
        color: root.color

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

        horizontalAlignment: root.words.textAlignment === "left"
                             ? Text.AlignLeft
                             : (root.words.textAlignment === "right"
                                ? Text.AlignRight : Text.AlignHCenter)

        wrapMode: root.fitsWidth ? Text.NoWrap : Text.WordWrap
        maximumLineCount: root.fitsWidth ? 1 : root.rows
        elide: root.fitsWidth ? Text.ElideNone : Text.ElideRight

        fontSizeMode: root.fitsWidth ? Text.HorizontalFit : Text.FixedSize
        minimumPixelSize: root.smallestPixelSize
    }
}
