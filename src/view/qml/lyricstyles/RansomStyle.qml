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
    // How fast the scraps go down, the last one's landing counted in.
    readonly property real pace: root.host ? root.host.paceFor(root.items.length * 40 + 90) : 1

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

    readonly property real inset: Math.ceil(root.size * 0.14) + 4

    function fit() {
        if (!root.host) {
            return;
        }
        root.size = Math.max(10, Math.min(root.height * 0.22, root.host.lineHeight * 1.6));
        Qt.callLater(root.shrink);
    }

    // Brought down whenever the note, laid out again, still does not fit:
    // asked when its height changes rather than straight after the size
    // does, because the scraps are only laid out once the frame is drawn,
    // and a note measured before that looked as if it fitted and was cut
    // off at the top and bottom of the box. The room kept free is for the
    // tilt and the lift of the scraps, which the layout does not count.
    //
    // A scrap wider than the note -- a word longer than the box is wide --
    // sits on a row of its own and runs out past the side however the rows
    // are broken. The scraps' widths follow the size at once, so they are
    // read from the scraps themselves; the note's own size is only right
    // once it has been laid out again, and reading it in between shrank
    // the words step after step to almost nothing.
    function widestScrap() {
        let widest = 0;
        for (let i = 0; i < scraps.count; ++i) {
            const scrap = scraps.itemAt(i);
            if (scrap) {
                widest = Math.max(widest, scrap.paperWidth);
            }
        }
        return widest;
    }

    function shrink() {
        while (root.widestScrap() > note.width + 0.5 && root.size > 8) {
            root.size = Math.max(8, root.size * 0.9);
        }
        // Asked again when the note has been laid out at the new size.
        if (note.height > root.height * 0.86 && root.size > 8) {
            root.size = Math.max(8, root.size * 0.9);
        }
    }

    onCurrentTextChanged: root.fit()
    onWidthChanged: root.fit()
    onHeightChanged: root.fit()
    Component.onCompleted: root.fit()

    Flow {
        id: note

        anchors.verticalCenter: parent.verticalCenter
        // Kept in from the sides by as much as a tilted scrap's corner and
        // its shadow reach past its place: laid out against the edge, the
        // corners of the outer scraps were cut off straight by the box.
        x: root.inset
        width: parent.width - root.inset * 2
        spacing: root.size * 0.3

        onHeightChanged: root.shrink()

        Repeater {
            id: scraps
            model: root.items

            Item {
                id: scrap

                required property string modelData
                required property int index

                readonly property var cut: LineStyle.randoms(scrap.modelData + ":" + root.index, 4)
                readonly property int paper: Math.floor(scrap.cut[0] * root.papers.length)

                // The scrap as it would be cut: its own size, straight.
                readonly property real paperWidth: Math.ceil(label.implicitWidth + root.size * 0.32)
                readonly property real paperHeight: Math.ceil(label.implicitHeight + root.size * 0.08)

                // Room round the scrap for its shadow and for the soft edge
                // a turned picture needs, so the edge drawn is the scrap's
                // own and not the edge of the square it is drawn on.
                readonly property real bleed: 6

                width: scrap.paperWidth
                height: scrap.paperHeight + root.size * 0.1
                opacity: root.host.moves ? 0 : 1

                // Drawn straight, at twice the screen's pixels, and only then
                // turned and smoothed down -- how the turned cards are drawn.
                // A rectangle turned as it is drawn steps from one row of
                // pixels to the next along every edge.
                Item {
                    id: sheet

                    x: -scrap.bleed
                    y: (scrap.cut[3] * 2 - 1) * root.size * 0.08 - scrap.bleed
                    width: scrap.paperWidth + scrap.bleed * 2
                    height: scrap.paperHeight + scrap.bleed * 2
                    rotation: (scrap.cut[2] * 2 - 1) * 6

                    layer.enabled: true
                    layer.smooth: true
                    layer.textureSize: Qt.size(Math.max(1, Math.ceil(sheet.width * Screen.devicePixelRatio * 2)),
                                               Math.max(1, Math.ceil(sheet.height * Screen.devicePixelRatio * 2)))

                    // Its shadow, a little soft at the edge.
                    Rectangle {
                        x: scrap.bleed + 1.5
                        y: scrap.bleed + 2.5
                        width: scrap.paperWidth
                        height: scrap.paperHeight
                        radius: 1
                        color: Qt.rgba(0, 0, 0, 0.16)
                    }
                    Rectangle {
                        x: scrap.bleed + 1
                        y: scrap.bleed + 1.5
                        width: scrap.paperWidth
                        height: scrap.paperHeight
                        color: Qt.rgba(0, 0, 0, 0.18)
                    }

                    Rectangle {
                        id: piece

                        x: scrap.bleed
                        y: scrap.bleed
                        width: scrap.paperWidth
                        height: scrap.paperHeight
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
                }

                SequentialAnimation {
                    running: root.host.moves
                    PauseAnimation { duration: scrap.index * 40 * root.pace }
                    ParallelAnimation {
                        NumberAnimation { target: scrap; property: "opacity"; to: 1; duration: 90 * root.pace }
                        NumberAnimation { target: scrap; property: "scale"; from: 1.15; to: 1; duration: 90 * root.pace; easing.type: Easing.OutCubic }
                    }
                }
            }
        }
    }
}
