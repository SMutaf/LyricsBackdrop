import QtQuick
import "linestyle.js" as LineStyle

// The line as a ransom note: every word cut from a different page, on its
// own scrap of paper in its own face, case and tilt. The cuts are worked out
// from the words themselves, so a line looks the same every time it comes
// round. When a line starts its scraps are stuck down in quick succession;
// that is a fixed flourish, not the words being sung.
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

    readonly property var faces: ["Oswald", "Playfair Display", "Space Mono", "Archivo Black", "Abril Fatface"]
    readonly property var papers: [root.host.paperColor,
                                   Qt.tint(root.host.paperColor, Qt.rgba(root.host.accentColor.r, root.host.accentColor.g,
                                                                         root.host.accentColor.b, 0.35)),
                                   root.host.panelColor,
                                   Qt.darker(root.host.paperColor, 1.08)]
    readonly property var cases: [Font.AllUppercase, Font.MixedCase, Font.Capitalize]

    // As large as fits: started large and brought down until the scraps fit
    // in the box.
    property real size: 20

    function fit() {
        root.size = Math.max(10, Math.min(root.height * 0.22, root.host.lineHeight * 1.6));
        Qt.callLater(root.shrink);
    }

    function shrink() {
        if (note.height > root.height * 0.94 && root.size > 8) {
            root.size = root.size * 0.88;
            Qt.callLater(root.shrink);
        }
    }

    onCurrentTextChanged: root.fit()
    onWidthChanged: root.fit()
    onHeightChanged: root.fit()
    Component.onCompleted: root.fit()

    Flow {
        id: note

        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        spacing: root.size * 0.3

        Repeater {
            model: root.items

            Item {
                id: scrap

                required property string modelData
                required property int index

                readonly property var cut: LineStyle.randoms(scrap.modelData + ":" + root.index, 4)
                readonly property int paper: Math.floor(scrap.cut[0] * root.papers.length)

                width: piece.width
                height: piece.height + root.size * 0.1
                opacity: root.host.moves ? 0 : 1

                Rectangle {
                    x: 2
                    y: 3
                    width: piece.width
                    height: piece.height
                    rotation: piece.rotation
                    color: Qt.rgba(0, 0, 0, 0.3)
                }

                Rectangle {
                    id: piece

                    y: (scrap.cut[3] * 2 - 1) * root.size * 0.08
                    width: label.implicitWidth + root.size * 0.32
                    height: label.implicitHeight + root.size * 0.08
                    rotation: (scrap.cut[2] * 2 - 1) * 6
                    color: root.papers[scrap.paper]

                    Text {
                        id: label
                        objectName: "lineLabel"

                        anchors.centerIn: parent
                        text: scrap.modelData
                        color: scrap.paper === 2 ? root.host.paperColor : "#111111"
                        font.family: root.faces[Math.floor(scrap.cut[1] * root.faces.length)]
                        font.weight: Font.Bold
                        font.pixelSize: root.size
                        font.capitalization: root.cases[Math.floor(scrap.cut[2] * root.cases.length)]
                    }
                }

                SequentialAnimation {
                    running: root.host.moves
                    PauseAnimation { duration: scrap.index * 40 }
                    ParallelAnimation {
                        NumberAnimation { target: scrap; property: "opacity"; to: 1; duration: 90 }
                        NumberAnimation { target: scrap; property: "scale"; from: 1.15; to: 1; duration: 90; easing.type: Easing.OutCubic }
                    }
                }
            }
        }
    }
}
