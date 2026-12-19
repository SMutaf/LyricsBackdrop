import QtQuick
import "linestyle.js" as LineStyle

// The line as a tower of words: one word to a row, heavy and condensed, set
// flush to one side, every other word in the accent. The whole tower is
// set again when a line starts; no word arrives on its own, because nothing
// says when each one is sung.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property var words_: LineStyle.wordsOf(LineStyle.lineAt(root.lyrics, root.index))

    // A word a storey, or a few to a storey when the box is too short for
    // so many: a storey thinner than the smallest type ran out past the
    // top and the foot of the box.
    readonly property var items: {
        const all = root.words_;
        const storeys = Math.max(1, Math.min(all.length, Math.floor(root.height / 14)));
        if (storeys >= all.length) {
            return all;
        }
        const out = [];
        const each = all.length / storeys;
        for (let i = 0; i < storeys; ++i) {
            out.push(all.slice(Math.round(i * each), Math.round((i + 1) * each)).join(" "));
        }
        return out;
    }
    readonly property string family: root.words.fontFamily !== "" ? root.words.fontFamily : "Oswald"
    readonly property int edge: root.words.textEffect === "outline" ? Text.Outline
                                : (root.words.textEffect === "shadow" ? Text.Raised : Text.Normal)
    readonly property color edgeColor: Qt.rgba(root.words.shadowColor.r, root.words.shadowColor.g,
                                               root.words.shadowColor.b, root.words.shadowOpacity)

    onIndexChanged: {
        if (root.host.moves) {
            arrive.restart();
        }
    }

    Column {
        id: tower

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter

        readonly property real row: Math.min(root.height / Math.max(1, root.items.length), root.height * 0.3)

        transform: Translate { id: lift }

        Repeater {
            model: root.items

            Text {
                objectName: "lineLabel"

                required property string modelData
                required property int index

                width: tower.width
                height: tower.row

                text: modelData
                color: index % 2 === 1 ? root.host.accentColor : root.host.activeColor
                fontSizeMode: Text.Fit
                minimumPixelSize: 8
                font.pixelSize: Math.max(8, Math.round(height * 1.3))
                font.family: root.family
                font.weight: Font.Bold
                font.capitalization: Font.AllUppercase
                horizontalAlignment: root.words.textAlignment === "right" ? Text.AlignRight
                                     : (root.words.textAlignment === "center" ? Text.AlignHCenter : Text.AlignLeft)
                verticalAlignment: Text.AlignVCenter
                style: root.edge
                styleColor: root.edgeColor
            }
        }
    }

    ParallelAnimation {
        id: arrive
        NumberAnimation { target: tower; property: "opacity"; from: 0; to: 1; duration: root.host.timed(160) }
        NumberAnimation { target: lift; property: "y"; from: tower.row * 0.4; to: 0; duration: root.host.timed(160); easing.type: Easing.OutCubic }
    }
}
