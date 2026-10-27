import QtQuick

// What there is to change, down the left.
//
// Two groups, because there are two kinds of thing: how the lyrics look, and
// every other setting. The look comes first and the themes come first within
// it, since starting from one of them is quicker than setting twenty
// properties and is what most people want from a window they have just
// opened. The categories under it come from the schema: a group added there
// appears here, named, without this file being opened.
Item {
    id: root

    property string section: ""
    property var settingsSections: []

    signal chosen(string id)

    EditorPalette { id: ui }

    // It scrolls, because a short window and a schema that grows are both
    // allowed to happen.
    Flickable {
        anchors.fill: parent
        anchors.margins: ui.pad

        contentWidth: width
        contentHeight: column.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds

        Column {
            id: column

            width: parent.width
            spacing: 4

            EditorSidebarHeading {
                width: parent.width
                label: qsTr("Look")
            }

            EditorCategoryRow {
                width: parent.width

                label: qsTr("Themes")
                current: root.section === "themes"
                onClicked: root.chosen("themes")
            }

            Repeater {
                model: editor.categories

                delegate: EditorCategoryRow {
                    id: category

                    required property var modelData

                    width: parent.width

                    label: category.modelData.label
                    current: root.section === category.modelData.id
                    onClicked: root.chosen(category.modelData.id)
                }
            }

            EditorSidebarHeading {
                width: parent.width
                label: qsTr("Settings")
            }

            Repeater {
                model: root.settingsSections

                delegate: EditorCategoryRow {
                    id: page

                    required property var modelData

                    width: parent.width

                    label: page.modelData.label
                    current: root.section === page.modelData.id
                    onClicked: root.chosen(page.modelData.id)
                }
            }
        }
    }
}
