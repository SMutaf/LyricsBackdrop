import QtQuick
import "linestyle.js" as LineStyle

// The line cut across the middle: when it starts, its top half slides in
// from one side and its bottom half from the other, and they meet with a
// thin seam of the accent between them that closes a moment later.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property string family: root.words.fontFamily !== "" ? root.words.fontFamily : "Oswald"
    readonly property real cut: 0.52

    // As large as the line can be on one row across the box, and no taller
    // than half of it.
    TextMetrics {
        id: measured
        font.family: root.family
        font.weight: Font.DemiBold
        font.pixelSize: 100
        text: root.currentText.toUpperCase()
    }

    readonly property real size: Math.max(8, Math.min(root.height * 0.45,
        measured.advanceWidth > 0 ? 100 * root.width * 0.96 / measured.advanceWidth : 100))

    onIndexChanged: {
        if (root.host.moves) {
            meet.restart();
        }
    }

    component Half: Text {
        objectName: "lineLabel"

        width: root.width
        height: root.height
        text: root.currentText
        color: root.host.activeColor
        font.family: root.family
        font.weight: Font.DemiBold
        font.pixelSize: root.size
        font.capitalization: Font.AllUppercase
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        style: root.words.textEffect === "outline" ? Text.Outline
               : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
        styleColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                            root.words.shadowColor.b, root.words.shadowOpacity)
    }

    Item {
        width: root.width
        height: root.height * root.cut
        clip: true
        transform: Translate { id: top }

        Half {}
    }

    Item {
        y: root.height * root.cut
        width: root.width
        height: root.height * (1 - root.cut)
        clip: true
        transform: Translate { id: bottom }

        Half { y: -root.height * root.cut }
    }

    Rectangle {
        id: seam

        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height * root.cut - 1
        width: Math.min(root.width, measured.advanceWidth * root.size / 100)
        height: 2
        color: root.host.accentColor
        opacity: 0
    }

    ParallelAnimation {
        id: meet

        NumberAnimation { target: top; property: "x"; from: -root.width * 0.6; to: 0; duration: root.host.timed(220); easing.type: Easing.OutExpo }
        NumberAnimation { target: bottom; property: "x"; from: root.width * 0.6; to: 0; duration: root.host.timed(220); easing.type: Easing.OutExpo }
        SequentialAnimation {
            PropertyAction { target: seam; property: "opacity"; value: 1 }
            PauseAnimation { duration: root.host.timed(520) }
            NumberAnimation { target: seam; property: "opacity"; to: 0; duration: root.host.timed(150) }
        }
    }
}
