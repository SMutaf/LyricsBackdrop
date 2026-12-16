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
    readonly property real step: Math.min(60, 420 / Math.max(1, root.items.length))

    property real size: 20

    function fit() {
        root.size = Math.max(12, root.host.lineHeight * 1.1);
        Qt.callLater(root.shrink);
    }

    function shrink() {
        if (page.height > root.height * 0.94 && root.size > 8) {
            root.size = root.size * 0.88;
            Qt.callLater(root.shrink);
        }
    }

    onCurrentTextChanged: root.fit()
    onWidthChanged: root.fit()
    onHeightChanged: root.fit()
    Component.onCompleted: root.fit()

    Flow {
        id: page

        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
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

                    readonly property var jitter: LineStyle.randoms(word.modelData + ":" + root.index, 2)

                    x: -3
                    y: label.y - 3 + (bar.jitter[0] * 2 - 1)
                    width: label.width + 6
                    height: label.height + 6 + (bar.jitter[1] * 2 - 1)
                    color: root.host.panelColor
                    opacity: root.host.animationsEnabled ? 0.96 : 0
                    transform: Scale { id: pull; origin.x: bar.width }
                }

                SequentialAnimation {
                    running: root.host.animationsEnabled
                    PauseAnimation { duration: 120 + word.index * root.step }
                    NumberAnimation {
                        target: root.host.moves ? pull : bar
                        property: root.host.moves ? "xScale" : "opacity"
                        to: 0
                        duration: root.host.moves ? 90 : 120
                    }
                }
            }
        }
    }
}
