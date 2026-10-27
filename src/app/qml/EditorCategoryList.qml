import QtQuick

// What there is to change, down the left.
//
// The themes first, because starting from one of them is quicker than
// setting twenty properties and is what most people want from an editor they
// have just opened. Under them the categories, which come from the schema:
// a group added there appears here, named, without this file being opened.
Item {
    id: root

    // True while the themes are the panel on the right rather than a
    // category of properties.
    property bool themesOpen: false

    signal themesRequested()
    signal categoryRequested(string id)

    EditorPalette { id: ui }

    Column {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: ui.pad
        spacing: 4

        EditorCategoryRow {
            width: parent.width

            label: qsTr("Themes")
            current: root.themesOpen
            onClicked: root.themesRequested()
        }

        Item {
            width: parent.width
            height: 17

            Rectangle {
                anchors.centerIn: parent
                width: parent.width
                height: 1
                color: ui.line
            }
        }

        Repeater {
            model: editor.categories

            delegate: EditorCategoryRow {
                id: entry

                required property var modelData

                width: parent.width

                label: entry.modelData.label
                current: !root.themesOpen && entry.modelData.id === editor.category
                onClicked: root.categoryRequested(entry.modelData.id)
            }
        }
    }
}
