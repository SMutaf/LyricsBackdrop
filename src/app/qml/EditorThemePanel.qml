import QtQuick
import QtQuick.Controls.Basic

// The themes: the presets the application ships with, and whatever the user
// has saved.
//
// Picking one is an edit like any other, so a preset tried and disliked is
// one undo away.
Item {
    id: root

    objectName: "themePanel"

    EditorPalette { id: ui }

    // A rack of them, as many across as fit. The user's own carry the tag
    // that says so, so they need no heading of their own.
    EditorFocusFollow { view: list }

    GridView {
        id: list

        // The cards kept made while scrolled past rather than made again
        // each time they come back, which drew them black until their
        // picture was found again. There are a few dozen at most.
        cacheBuffer: 100000

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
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

        model: themes

        delegate: Item {
            id: cell

            required property int index
            required property string name
            required property bool yours
            required property bool isCurrent
            required property var look
            required property string previewKey
            required property string shippedPicture

            width: list.cellWidth
            height: list.cellHeight

            EditorThemeCard {
                width: parent.width - 10

                index: cell.index
                name: cell.name
                yours: cell.yours
                isCurrent: cell.isCurrent
                look: cell.look
                previewKey: cell.previewKey
                shippedPicture: cell.shippedPicture

                onClicked: themes.choose(cell.index)
            }
        }
    }
}
