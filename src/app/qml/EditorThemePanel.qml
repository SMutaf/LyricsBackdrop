import QtQuick
import QtQuick.Dialogs

// The themes: the presets the application ships with, and whatever the user
// has saved.
//
// Picking one is an edit like any other, so a preset tried and disliked is
// one undo away. Saving puts the look in the same list, beside the presets,
// which is the only way a person can tell that their own themes and the
// built-in ones are the same kind of thing.
Item {
    id: root

    objectName: "themePanel"

    EditorPalette { id: ui }

    // A rack of them, as many across as fit. The user's own carry the tag
    // that says so, so they need no heading of their own.
    GridView {
        id: list

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: footer.top
        anchors.leftMargin: ui.pad
        anchors.rightMargin: ui.pad - 10
        anchors.topMargin: 6
        anchors.bottomMargin: ui.gap

        readonly property int across: Math.max(1, Math.floor(width / 230))

        cellWidth: Math.floor(width / across)
        cellHeight: (cellWidth - 12) * Math.max(1, preview.screenSize.height) / Math.max(1, preview.screenSize.width) + 48

        clip: true
        boundsBehavior: Flickable.StopAtBounds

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

    // --- Keeping one, and moving one between machines ----------------------

    Column {
        id: footer

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: ui.pad
        anchors.rightMargin: ui.pad
        anchors.bottomMargin: ui.pad

        spacing: 8

        Rectangle {
            width: parent.width
            height: 1
            color: ui.line
        }

        // Keeping this look as a theme, and moving one between machines, on
        // one row so the rack above keeps the room.
        Row {
            width: parent.width
            spacing: 6

            EditorTextField {
                id: nameField

                width: parent.width - saveButton.width - importButton.width
                       - exportButton.width - parent.spacing * 3

                value: themes.suggestedName
                placeholder: qsTr("Name this look to keep it")

                // Enter does what the button does, and leaving the box does
                // nothing: saving is something somebody asks for.
                onAccepted: function(typed) { themes.saveCurrentAs(typed); }
            }

            EditorButton {
                id: saveButton

                label: qsTr("Save as theme")
                onClicked: themes.saveCurrentAs(nameField.typed)
            }

            EditorButton {
                id: importButton

                label: qsTr("Import…")
                onClicked: importDialog.open()
            }

            EditorButton {
                id: exportButton

                label: qsTr("Export…")
                onClicked: exportDialog.open()
            }
        }

        Text {
            width: parent.width

            visible: themes.message !== ""
            text: themes.message
            wrapMode: Text.WordWrap
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }
    }

    FileDialog {
        id: importDialog

        title: qsTr("Open a theme file")
        nameFilters: [qsTr("Theme files (*.json)")]

        onAccepted: themes.importFile(importDialog.selectedFile)
    }

    FileDialog {
        id: exportDialog

        title: qsTr("Save the theme as a file")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: [qsTr("Theme files (*.json)")]

        onAccepted: themes.exportCurrentTo(exportDialog.selectedFile)
    }
}
