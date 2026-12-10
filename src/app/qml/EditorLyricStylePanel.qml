import QtQuick

// How the words themselves are shown, or which card they sit in: a card for
// each way, and whatever the chosen one has to be set.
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

    ListView {
        id: list

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: settings.top
        anchors.leftMargin: ui.pad
        anchors.rightMargin: ui.pad
        anchors.topMargin: 4
        anchors.bottomMargin: ui.gap

        clip: true
        spacing: 12
        boundsBehavior: Flickable.StopAtBounds

        model: root.styles

        header: Item {
            width: list.width
            height: 34

            Text {
                anchors.left: parent.left
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 8

                text: root.heading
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

        delegate: EditorLyricStyleCard {
            width: list.width

            onClicked: editor.setValue("lyrics", root.key, root.styles.idAt(index))
        }
    }

    // What the chosen style adds, if anything. The rows come from the schema
    // like every other control in this window, and a setting that belongs to
    // another style is not among them.
    Item {
        id: settings

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        height: Math.min(parent.height / 2, rows.contentHeight + ui.pad * 2)
        visible: rows.count > 0

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: ui.pad
            anchors.rightMargin: ui.pad

            height: 1
            color: ui.line
        }

        ListView {
            id: rows

            anchors.fill: parent
            anchors.leftMargin: ui.pad
            anchors.rightMargin: ui.pad
            anchors.topMargin: ui.pad
            anchors.bottomMargin: ui.pad

            clip: true
            spacing: 0
            boundsBehavior: Flickable.StopAtBounds

            model: editor.properties

            delegate: EditorPropertyRow {
                width: rows.width
            }
        }
    }
}
