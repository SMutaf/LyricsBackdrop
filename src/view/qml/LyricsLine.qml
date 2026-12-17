import QtQuick
import "lyricstyles/linestyle.js" as LineStyle

// One lyric line.
//
// The further a line is from the current one, the fainter and smaller it gets,
// which is what makes the current line stand out without hiding what is
// coming. A line that reaches the top or bottom of the box fades out as it
// goes, so the edge of the box is soft rather than a cut.
//
// The shadow is a second copy of the text behind the first, offset by a pixel
// or two, rather than a blur. A blur would be recomputed on every frame of
// every scroll; two pieces of text are drawn once and cached by the scene
// graph, and over the dim area behind them that is all the separation the text
// needs.
Item {
    id: root

    required property string lineText
    required property int distance
    required property bool isActive

    // Whether this line is worth building at all. Set from outside, and never
    // from anything that depends on where this line ended up: the column
    // leaves out what is not visible, so a visibility that moved with the
    // layout would move the layout.
    required property bool withinWindow

    // The lyrics layer's properties, straight from the document.
    required property var words

    // What the current line is drawn in, which the document may have asked
    // to take from the album art.
    required property color activeColor

    required property bool animationsEnabled
    required property bool fadesWords
    required property bool scalesLines
    required property int easingType

    // The box's top and bottom in the column's coordinates, and how far from
    // each the fade reaches. Zero means there is nothing beyond that edge, so
    // nothing there to fade.
    required property real viewTop
    required property real viewBottom
    required property real fadeTopPx
    required property real fadeBottomPx

    // Full in the middle of the box, nothing once past an edge.
    readonly property real edgeOpacity: {
        const centre = y + lag + height / 2;

        let factor = 1.0;
        if (fadeTopPx > 0) {
            factor = Math.min(factor, (centre - viewTop) / fadeTopPx);
        }
        if (fadeBottomPx > 0) {
            factor = Math.min(factor, (viewBottom - centre) / fadeBottomPx);
        }

        return Math.max(0.0, Math.min(1.0, factor));
    }

    readonly property real lineOpacity: isActive ? 1.0 : words.inactiveOpacity

    // How far this line still has to go to catch up with the column. When the
    // list moves, each line sets off a moment after the one nearer the line
    // being sung, so the list settles like a ripple rather than a block.
    property real lag: 0

    // How tall the line may be, or nought for no limit: the box it scrolls
    // in. A line is set smaller where it would otherwise not fit -- a word
    // wider than a narrow box, or more rows than a short box holds -- and at
    // the size asked for everywhere else.
    property real room: 0

    FontMetrics {
        id: measure

        font.family: label.font.family
        font.weight: root.words.fontWeight
        font.pixelSize: Math.max(1, root.words.fontSizePx)
    }

    // The line is scaled as well as set, so what has to fit is the line at
    // the larger of its two scales.
    readonly property real largest: Math.max(0.01, root.words.activeScale, root.words.inactiveScale)
    readonly property int fittedPx: LineStyle.fitSize(measure, root.lineText, root.words.fontSizePx,
                                                      {width: root.width / root.largest,
                                                       height: root.room > 0 ? root.room / root.largest : undefined,
                                                       rows: root.words.maxWrappedRows})

    function follow(delta, duration) {
        settle.stop();
        root.lag -= delta;
        settle.from = root.lag;
        settle.duration = duration;
        settle.start();
    }

    NumberAnimation {
        id: settle

        target: root
        property: "lag"
        to: 0
        // Quick to leave and slow to arrive.
        easing.type: Easing.BezierSpline
        easing.bezierCurve: [0.05, 0.7, 0.1, 1, 1, 1]
    }

    transform: Translate { y: root.lag }

    width: parent ? parent.width : 0
    height: label.height

    visible: withinWindow
    opacity: lineOpacity * edgeOpacity

    // Scaled about the anchored edge, so growing the current line does not
    // nudge it off the alignment the document asked for.
    scale: isActive ? words.activeScale : words.inactiveScale
    transformOrigin: words.textAlignment === "left"
                     ? Item.Left
                     : (words.textAlignment === "right" ? Item.Right : Item.Center)

    Behavior on opacity {
        enabled: root.animationsEnabled && root.fadesWords && root.words.durationMs > 0
        NumberAnimation {
            duration: root.words.durationMs
            easing.type: root.easingType
        }
    }

    Behavior on scale {
        enabled: root.animationsEnabled && root.scalesLines && root.words.durationMs > 0
        NumberAnimation {
            duration: root.words.durationMs
            easing.type: root.easingType
        }
    }

    // A second copy of the words behind the first, offset by a pixel or two.
    // A blur would be recomputed on every frame of every scroll; this is
    // drawn once and cached by the scene graph.
    Text {
        id: shadow

        objectName: "lineShadow"

        x: root.words.shadowOffsetPx
        y: root.words.shadowOffsetPx
        width: label.width

        visible: root.words.textEffect === "shadow" && root.words.shadowOffsetPx > 0
                 && root.words.shadowOpacity > 0
        opacity: root.words.shadowOpacity

        text: label.text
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

        text: root.lineText
        color: root.isActive ? root.activeColor : root.words.inactiveColor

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
        font.pixelSize: root.fittedPx
        font.weight: root.words.fontWeight

        horizontalAlignment: root.words.textAlignment === "left"
                             ? Text.AlignLeft
                             : (root.words.textAlignment === "right"
                                ? Text.AlignRight : Text.AlignHCenter)

        wrapMode: Text.WordWrap
        maximumLineCount: root.words.maxWrappedRows
        elide: Text.ElideRight

        Behavior on color {
            enabled: root.animationsEnabled && root.fadesWords && root.words.durationMs > 0
            ColorAnimation {
                duration: root.words.durationMs
            }
        }
    }
}

