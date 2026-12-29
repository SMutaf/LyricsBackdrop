import QtQuick
import "linestyle.js" as LineStyle

// A classified page: the line arrives under black bars, and when it starts
// the bars are pulled off from left to right, one after another, all of them
// gone within half a second. Which bar goes when is a fixed flourish, not
// the word being sung.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property var items: LineStyle.wordsOf(root.currentText)
    readonly property real pace: root.host ? root.host.paceFor(630) : 1
    readonly property real step: Math.min(60, 420 / Math.max(1, root.items.length))

    readonly property int basePx: Math.max(12, Math.round(root.host.lineHeight * 1.1))

    FontMetrics {
        id: measure
        font.family: root.words.fontFamily !== "" ? root.words.fontFamily : "Space Mono"
        font.weight: Font.Bold
        font.pixelSize: root.basePx
    }

    // As large as fits: worked out from the words' own widths rather than
    // by shrinking until the laid-out page looked small enough, which was
    // measured before the page was laid out and cut it at the top and foot.
    // A row is a word and a fifth high and the rows are a gap apart.
    readonly property real size: LineStyle.fitSize(measure, root.currentText, root.basePx,
                                                   {width: root.width - 8, height: root.height * 0.96,
                                                    gap: 0.55,
                                                    lineHeight: 1.2 + 0.55 * root.basePx / Math.max(1, measure.height),
                                                    smallest: 8})

    Flow {
        id: page

        anchors.verticalCenter: parent.verticalCenter
        // Kept in from the sides by the bars' overhang.
        x: 4
        width: parent.width - 8
        spacing: root.size * 0.55

        Repeater {
            model: root.items

            Item {
                id: word

                required property string modelData
                required property int index

                width: label.implicitWidth
                height: label.implicitHeight * 1.2

                Text {
                    id: label
                    objectName: "lineLabel"

                    anchors.verticalCenter: parent.verticalCenter
                    text: word.modelData
                    color: root.host.activeColor
                    font.family: root.words.fontFamily !== "" ? root.words.fontFamily : "Space Mono"
                    font.weight: Font.Bold
                    font.pixelSize: root.size
                    style: root.words.textEffect === "outline" ? Text.Outline
                           : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
                    styleColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                        root.words.shadowColor.b, root.words.shadowOpacity)
                }

                Rectangle {
                    id: bar
                    objectName: "redactionBar"

                    readonly property var jitter: LineStyle.randoms(word.modelData + ":" + root.index, 2)

                    x: -3
                    y: label.y - 3 + (bar.jitter[0] * 2 - 1)
                    width: label.width + 6
                    height: label.height + 6 + (bar.jitter[1] * 2 - 1)
                    color: root.host.panelColor
                    opacity: 0
                    transform: Scale { id: pull; origin.x: bar.width }
                }

                // Once, as the line comes. A desktop uncovered in the middle of
                // one finds its words read already, not under their bars again.
                Component.onCompleted: {
                    if (root.host.animationsEnabled) {
                        bar.opacity = 0.96;
                        uncover.start();
                    }
                }

                Connections {
                    target: root.host
                    function onAnimationsEnabledChanged() { uncover.complete(); }
                }

                SequentialAnimation {
                    id: uncover

                    PauseAnimation { duration: (120 + word.index * root.step) * root.pace }
                    NumberAnimation {
                        target: root.host.moves ? pull : bar
                        property: root.host.moves ? "xScale" : "opacity"
                        to: 0
                        duration: (root.host.moves ? 90 : 120) * root.pace
                    }
                }
            }
        }
    }
}
