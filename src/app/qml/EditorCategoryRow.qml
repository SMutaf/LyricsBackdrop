import QtQuick

// One row of the left-hand list.
//
// The categories come from the schema and the themes do not, so there are
// two kinds of row in that list and one shape for both of them.
Item {
    id: root

    objectName: "categoryRow"

    property string label: ""
    property bool current: false

    signal clicked()

    height: 40

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: 8

        color: {
            if (root.current) {
                return ui.raised;
            }
            return area.containsMouse ? ui.panel : "transparent";
        }

        Behavior on color {
            ColorAnimation { duration: 90 }
        }
    }

    // The one mark that says which row is open. A filled row would compete
    // with the preview, which is the thing worth looking at.
    Rectangle {
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        width: 3
        height: root.current ? 20 : 0
        radius: 2
        color: ui.accent

        Behavior on height {
            NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
        }
    }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.right: parent.right
        anchors.rightMargin: 8
        anchors.verticalCenter: parent.verticalCenter

        text: root.label
        elide: Text.ElideRight
        color: root.current ? ui.text : ui.textDim
        font.pixelSize: ui.fontSize
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
