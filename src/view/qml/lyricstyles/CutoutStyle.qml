import QtQuick
import "linestyle.js" as LineStyle

// The line cut out of a plate: a dark panel with the letters as windows in
// it, the wallpaper showing through them a little brighter than it is. The
// plate is what the words read against, so they read on any wallpaper.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: LineStyle.lineAt(root.lyrics, root.index)

    onIndexChanged: {
        if (root.host.moves) {
            settle.restart();
        }
    }

    Rectangle {
        id: plate

        anchors.centerIn: parent
        width: parent.width
        height: Math.min(parent.height, parent.width * 0.5)
        visible: root.currentText !== ""
        color: root.host.panelColor
        opacity: 0.9
    }

    ThroughText {
        id: letters

        anchors.fill: plate
        anchors.margins: plate.height * 0.08
        visible: plate.visible

        text: root.currentText
        ground: root.host.ground
        mode: 0
        plainColor: root.host.paperColor
        plate: root.host.panelColor
        family: root.words.fontFamily !== "" ? root.words.fontFamily : "Oswald"
    }

    NumberAnimation {
        id: settle
        target: letters
        property: "scale"
        from: 1.03
        to: 1.0
        duration: root.host.timed(120)
        easing.type: Easing.OutCubic
        onFinished: letters.measure()
    }
}
