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

    ListView {
        id: list

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: footer.top
        anchors.leftMargin: ui.pad
        anchors.rightMargin: ui.pad
        anchors.topMargin: 4
        anchors.bottomMargin: ui.gap

        clip: true
        spacing: 12
        boundsBehavior: Flickable.StopAtBounds

        model: themes

        section.property: "section"
        section.criteria: ViewSection.FullString
        section.delegate: Item {
            id: heading

            required property string section

            width: list.width
            height: 34

            Text {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8

                text: heading.section
                color: ui.textDim
                font.pixelSize: ui.smallFontSize
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 1
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 2
                height: 1
                color: ui.line
            }
        }

        delegate: EditorThemeCard {
            width: list.width
            onClicked: themes.choose(index)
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

        Item {
            width: parent.width
            height: 6
        }

        Text {
            text: qsTr("Keep this look as a theme")
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
            font.capitalization: Font.AllUppercase
            font.letterSpacing: 1
        }

        Row {
            width: parent.width
            spacing: 8

            EditorTextField {
                id: nameField

                width: parent.width - saveButton.width - parent.spacing

                value: themes.suggestedName
                placeholder: qsTr("Name it")

                // Enter does what the button does, and leaving the box does
                // nothing: saving is something somebody asks for.
                onAccepted: function(typed) { themes.saveCurrentAs(typed); }
            }

            EditorButton {
                id: saveButton

                label: qsTr("Save")
                onClicked: themes.saveCurrentAs(nameField.typed)
            }
        }

        Row {
            width: parent.width
            spacing: 8

            EditorButton {
                label: qsTr("Import…")
                onClicked: importDialog.open()
            }

            EditorButton {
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
