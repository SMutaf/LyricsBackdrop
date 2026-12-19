import QtQuick
import "linestyle.js" as LineStyle

// The line drawn as the wallpaper turned inside out: wherever a letter is,
// what is behind it is shown in its opposite colours. The words always stand
// apart from the wallpaper and still look like part of it.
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
        if (root.host.animationsEnabled) {
            arrive.restart();
        }
    }

    ThroughText {
        id: letters

        anchors.fill: parent
        // The slide in is followed too, so the letters are right over what
        // they cross on the way rather than catching up when they land.
        transform: Translate { id: shift; onXChanged: letters.measure() }

        text: root.currentText
        ground: root.host.ground
        mode: 1
        rows: 4
        plainColor: root.host.activeColor
        family: root.words.fontFamily !== "" ? root.words.fontFamily : "Archivo Black"
        weight: Font.Normal
        alignment: root.words.textAlignment === "left" ? Text.AlignLeft
                   : (root.words.textAlignment === "right" ? Text.AlignRight : Text.AlignHCenter)
    }

    // Where the letters are over the wallpaper is read again once they
    // have stopped moving.
    ParallelAnimation {
        id: arrive
        onFinished: letters.measure()
        NumberAnimation { target: letters; property: "opacity"; from: 0; to: 1; duration: root.host.timed(300) }
        NumberAnimation {
            target: shift
            property: "x"
            from: root.host.moves ? 40 : 0
            to: 0
            duration: root.host.timed(300)
            easing.type: Easing.OutCubic
        }
    }
}
