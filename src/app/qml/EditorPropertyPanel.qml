import QtQuick

// The controls for whichever category is open.
//
// It is a list of whatever the editor says belongs to that category, grouped
// by the layer each property is on. Nothing here knows the name of a single
// property.
Item {
    id: root

    objectName: "propertyPanel"

    EditorPalette { id: ui }

    ListView {
        id: list

        anchors.fill: parent
        anchors.leftMargin: ui.pad
        anchors.rightMargin: ui.pad
        anchors.topMargin: 4
        anchors.bottomMargin: ui.pad

        clip: true
        spacing: 0
        boundsBehavior: Flickable.StopAtBounds

        model: editor.properties

        section.property: "layerLabel"
        section.criteria: ViewSection.FullString
        section.delegate: Item {
            id: heading

            required property string section

            width: list.width
            height: heading.section === "" ? 0 : 34
            visible: heading.section !== ""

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

        delegate: EditorPropertyRow {
            width: list.width
        }

        // Nothing to say rather than an empty panel, for a category whose
        // properties are all on a layer this document does not have.
        Text {
            anchors.centerIn: parent
            visible: list.count === 0 || list.contentHeight < 2
            text: qsTr("Nothing to change here")
            color: ui.textDim
            font.pixelSize: ui.fontSize
        }
    }
}
