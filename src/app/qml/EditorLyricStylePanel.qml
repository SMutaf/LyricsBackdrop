import QtQuick
import QtQuick.Controls.Basic

// How the words themselves are shown, or which card they sit in: a card for
// each way. What the chosen one has to be set is on the mixer beside it.
//
// The cards are the same cards the themes use, because they are the same kind
// of thing: the real view drawing the look being edited, here in each style
// rather than in each theme. Picking one is an edit like any other, so a
// style tried and disliked is one undo away.
Item {
    id: root

    objectName: "lyricStylePanel"

    // Which of the words' choices the cards are of, what lists them, and
    // what the list is headed.
    property string key: "lyricStyle"
    property var styles: lyricStyles
    property string heading: qsTr("Style")

    EditorPalette { id: ui }

    EditorFocusFollow { view: list }

    GridView {
        id: list

        // The cards kept made while scrolled past rather than made again
        // each time they come back, which drew them black until their
        // picture was found again. There are a few dozen at most.
        cacheBuffer: 100000

        anchors.fill: parent
        anchors.leftMargin: ui.pad
        anchors.rightMargin: ui.pad - 10
        anchors.topMargin: 6
        anchors.bottomMargin: ui.pad

        readonly property int across: Math.max(1, Math.floor(width / 230))

        cellWidth: Math.floor(width / across)
        cellHeight: (cellWidth - 12) * Math.max(1, preview.screenSize.height) / Math.max(1, preview.screenSize.width) + 12

        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: EditorScrollBar {}

        model: root.styles

        delegate: Item {
            id: cell

            required property int index
            required property string name
            required property bool yours
            required property bool isCurrent
            required property var look
            required property string previewKey
            required property string shippedPicture
            required property bool showsBehind
            required property bool followsWords

            width: list.cellWidth
            height: list.cellHeight

            EditorLyricStyleCard {
                width: parent.width - 10

                index: cell.index
                name: cell.name
                yours: cell.yours
                isCurrent: cell.isCurrent
                look: cell.look
                previewKey: cell.previewKey
                shippedPicture: cell.shippedPicture
                showsBehind: cell.showsBehind
                followsWords: cell.followsWords

                onClicked: editor.setValue("lyrics", root.key, root.styles.idAt(cell.index))
            }
        }
    }
}
