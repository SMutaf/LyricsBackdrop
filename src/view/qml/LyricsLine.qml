import QtQuick

// One lyric line.
//
// The further a line is from the current one, the fainter and smaller it gets,
// which is what makes the current line stand out without hiding what is
// coming.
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
    required property var theme
    required property bool animationsEnabled

    // Nothing outside the window the theme asks for is drawn at all, so a song
    // with three hundred lines costs what one with ten costs.
    readonly property bool withinWindow: distance <= 0
                                         ? -distance <= theme.linesAbove
                                         : distance <= theme.linesBelow

    readonly property bool isActive: distance === 0

    width: parent ? parent.width : 0
    height: label.height

    visible: withinWindow && opacity > 0
    opacity: !withinWindow ? 0.0 : (isActive ? 1.0 : theme.inactiveOpacity)

    // Scaled about the anchored edge, so growing the active line does not
    // nudge it off the alignment the theme asked for.
    scale: isActive ? 1.0 : theme.inactiveScale
    transformOrigin: theme.horizontalAlignment === "left"
                     ? Item.Left
                     : (theme.horizontalAlignment === "right" ? Item.Right : Item.Center)

    Behavior on opacity {
        enabled: root.animationsEnabled && root.theme.animationDurationMs > 0
        NumberAnimation {
            duration: root.theme.animationDurationMs
            easing.type: Easing.OutCubic
        }
    }

    Behavior on scale {
        enabled: root.animationsEnabled && root.theme.animationDurationMs > 0
        NumberAnimation {
            duration: root.theme.animationDurationMs
            easing.type: Easing.OutCubic
        }
    }

    Text {
        id: shadow

        x: root.theme.shadowOffsetPx
        y: root.theme.shadowOffsetPx
        width: label.width

        visible: root.theme.shadowOffsetPx > 0 && root.theme.shadowOpacity > 0
        opacity: root.theme.shadowOpacity

        text: label.text
        font: label.font
        color: root.theme.shadowColor
        horizontalAlignment: label.horizontalAlignment
        wrapMode: label.wrapMode
        maximumLineCount: label.maximumLineCount
        elide: label.elide
    }

    Text {
        id: label

        width: parent.width

        text: root.lineText
        color: root.isActive ? root.theme.activeLineColor : root.theme.inactiveLineColor

        font.family: root.theme.fontFamily === ""
                     ? Qt.application.font.family
                     : root.theme.fontFamily
        font.pixelSize: root.theme.fontSizePx
        font.weight: root.theme.fontWeight

        horizontalAlignment: root.theme.horizontalAlignment === "left"
                             ? Text.AlignLeft
                             : (root.theme.horizontalAlignment === "right"
                                ? Text.AlignRight : Text.AlignHCenter)

        wrapMode: Text.WordWrap
        maximumLineCount: 3
        elide: Text.ElideRight

        Behavior on color {
            enabled: root.animationsEnabled && root.theme.animationDurationMs > 0
            ColorAnimation {
                duration: root.theme.animationDurationMs
            }
        }
    }
}
