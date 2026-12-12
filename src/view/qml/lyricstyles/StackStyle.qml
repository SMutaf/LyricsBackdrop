import QtQuick

// Each line on a card of its own, the cards stacked like notifications.
//
// The line being sung is on the front card, low in the box. When the next
// line comes its card slides up from below into the front, and the cards
// behind step back: each one a little higher, a little smaller and fainter
// than the one in front of it, so the last few lines are still there to be
// read, receding. Every card is the same height -- two rows of words -- so
// the stack stays even whatever the lines are.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property bool moving: root.host !== null && root.host.animationsEnabled && root.words.durationMs > 0

    readonly property real fontPx: root.words ? Math.round(root.words.fontSizePx * root.words.activeScale) : 20
    readonly property real pad: root.fontPx * 0.6
    readonly property real cardHeight: root.host ? root.host.lineHeight * root.words.activeScale * 2 + root.pad * 2 : 60
    readonly property real frontY: root.height - root.cardHeight - root.fontPx * 0.25
    readonly property real peek: Math.max(root.fontPx * 0.55, root.words ? root.words.lineSpacingPx : 0)

    Repeater {
        model: root.lyrics ? root.lyrics.lines : []

        delegate: Item {
            id: card

            required property string modelData
            required property int index

            // How far back in the stack: nought at the front, one for the
            // line before, and so on; minus one for the line still to come.
            readonly property int back: root.activeIndex - card.index

            visible: card.back >= -1 && card.back <= 4
            z: -card.back

            width: root.width
            height: root.cardHeight
            transformOrigin: Item.Top

            y: card.back < 0 ? root.height + root.fontPx * 0.4 : root.frontY - card.back * root.peek
            scale: card.back <= 0 ? 1.0 : Math.max(0.7, 1.0 - 0.06 * card.back)
            opacity: card.back < 0 ? 0.0 : (card.back <= 2 ? 1.0 - 0.25 * card.back : 0.0)

            Behavior on y {
                enabled: root.moving
                NumberAnimation { duration: root.words.durationMs; easing.type: root.host.easingType }
            }
            Behavior on scale {
                enabled: root.moving
                NumberAnimation { duration: root.words.durationMs; easing.type: root.host.easingType }
            }
            Behavior on opacity {
                enabled: root.moving
                NumberAnimation { duration: root.words.durationMs; easing.type: Easing.OutQuad }
            }

            Rectangle {
                anchors.fill: parent
                radius: root.fontPx * 0.5
                color: Qt.rgba(root.words.shadowColor.r * 0.6 + 0.04, root.words.shadowColor.g * 0.6 + 0.04,
                               root.words.shadowColor.b * 0.6 + 0.05, 0.93)
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.12)
            }

            StyledLine {
                x: root.pad
                width: parent.width - root.pad * 2
                anchors.verticalCenter: parent.verticalCenter

                words: Object.assign({}, root.words, { maxWrappedRows: 2 })
                text: card.modelData
                color: card.back === 0 ? root.host.activeColor : root.words.inactiveColor
                pixelSize: root.fontPx

                // The lines further back keep their words only as long as
                // they can still be read.
                opacity: card.back === 0 ? 1.0 : 0.0

                Behavior on opacity {
                    enabled: root.moving
                    NumberAnimation { duration: root.words.durationMs }
                }
            }
        }
    }
}
