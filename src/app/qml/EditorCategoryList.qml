import QtQuick

// The categories down the left.
//
// They come from the schema, like everything else in this window: a group
// added there appears here, named, without this file being opened.
Item {
    id: root

    EditorPalette { id: ui }

    Column {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: ui.pad
        spacing: 4

        Repeater {
            model: editor.categories

            delegate: Item {
                id: entry

                required property var modelData

                readonly property bool current: entry.modelData.id === editor.category

                width: parent.width
                height: 40

                Rectangle {
                    anchors.fill: parent
                    radius: 8

                    color: {
                        if (entry.current) {
                            return ui.raised;
                        }
                        return area.containsMouse ? ui.panel : "transparent";
                    }

                    Behavior on color {
                        ColorAnimation { duration: 90 }
                    }
                }

                // The one mark that says which category is open. A filled
                // row would compete with the preview, which is the thing
                // worth looking at.
                Rectangle {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    width: 3
                    height: entry.current ? 20 : 0
                    radius: 2
                    color: ui.accent

                    Behavior on height {
                        NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
                    }
                }

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 16
                    anchors.verticalCenter: parent.verticalCenter

                    text: entry.modelData.label
                    color: entry.current ? ui.text : ui.textDim
                    font.pixelSize: ui.fontSize
                }

                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: editor.category = entry.modelData.id
                }
            }
        }
    }
}
