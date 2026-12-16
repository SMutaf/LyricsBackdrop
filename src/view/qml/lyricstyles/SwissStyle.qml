import QtQuick
import "linestyle.js" as LineStyle

// A page of International-style typography: the line set large, flush left
// and ragged right on a twelve-column grid, with the line's number and a
// rule in the accent in the two columns beside it, and the next line small
// and faint underneath. Nothing moves between lines.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)
    readonly property string nextText: LineStyle.lineAt(root.lyrics, root.index + 1)
    readonly property real gutter: root.width / 12
    readonly property int edge: root.words.textEffect === "outline" ? Text.Outline
                                : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
    readonly property color edgeColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                               root.words.shadowColor.b, root.words.shadowOpacity)

    onIndexChanged: {
        if (root.host.animationsEnabled) {
            arrive.restart();
        }
    }

    Item {
        id: meta

        width: root.gutter * 2 - 8
        height: number.y + number.height
        visible: root.currentText !== ""

        Rectangle {
            width: parent.width
            height: 2
            color: root.host.accentColor
        }

        Text {
            id: number

            y: 8
            width: parent.width
            text: root.lyrics ? LineStyle.padded(root.index + 1) + "/" + LineStyle.padded(root.lyrics.lines.length) : ""
            color: root.host.activeColor
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 8
            font.pixelSize: Math.max(10, Math.round(root.host.lineHeight * 0.35))
            font.family: "Space Mono"
            style: root.edge
            styleColor: root.edgeColor
        }
    }

    Column {
        id: page

        x: root.gutter * 3
        width: root.width - root.gutter * 3
        spacing: main.fontInfo.pixelSize * 0.5
        transform: Translate { id: drop }

        Text {
            id: main
            objectName: "lineLabel"

            width: parent.width
            height: root.height * 0.72
            text: root.currentText
            color: root.host.activeColor
            wrapMode: Text.WordWrap
            maximumLineCount: 4
            fontSizeMode: Text.Fit
            minimumPixelSize: 8
            font.pixelSize: Math.max(8, Math.round(height * 0.45))
            font.family: root.words.fontFamily !== "" ? root.words.fontFamily : "Archivo Black"
            lineHeight: 0.95
            horizontalAlignment: Text.AlignLeft
            verticalAlignment: Text.AlignTop
            style: root.edge
            styleColor: root.edgeColor
        }

        Text {
            objectName: "lineLabel"

            width: parent.width
            text: root.nextText
            color: root.words.inactiveColor
            opacity: root.words.inactiveOpacity
            elide: Text.ElideRight
            font.pixelSize: Math.max(10, Math.round(main.fontInfo.pixelSize * 0.28))
            font.family: root.words.fontFamily !== "" ? root.words.fontFamily : Qt.application.font.family
            font.weight: Font.DemiBold
            style: root.edge
            styleColor: root.edgeColor
        }
    }

    ParallelAnimation {
        id: arrive
        NumberAnimation { target: page; property: "opacity"; from: 0; to: 1; duration: 240 }
        NumberAnimation {
            target: drop
            property: "y"
            from: root.host.moves ? main.fontInfo.pixelSize * 0.3 : 0
            to: 0
            duration: 240
            easing.type: Easing.OutCubic
        }
    }
}
