import QtQuick
import QtQuick.Controls.Basic

import "../view/screens/screens.js" as Screens

// The screens to pick from: the ones that are only the song's line, the loud ones
// among them, and the ones that show the time beside it.
Item {
    id: root

    objectName: "screenPanel"

    property bool live: true

    EditorPalette { id: ui }

    EditorFocusFollow { view: list }

    Flickable {
        id: list

        anchors.fill: parent
        anchors.leftMargin: ui.pad
        anchors.rightMargin: ui.pad - 10
        anchors.topMargin: 6
        anchors.bottomMargin: ui.pad

        contentWidth: width
        contentHeight: column.height
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: EditorScrollBar {}

        readonly property int across: Math.max(1, Math.floor(width / 200))
        readonly property real cell: Math.floor(width / across)

        Column {
            id: column

            width: parent.width

            Repeater {
                model: [{ "kind": "line", "label": qsTr("Only the line") },
                        { "kind": "loud", "label": qsTr("Loud") },
                        { "kind": "clock", "label": qsTr("With the time") }]

                delegate: Column {
                    id: group

                    required property var modelData

                    width: column.width

                    Text {
                        height: 26
                        verticalAlignment: Text.AlignVCenter
                        text: group.modelData.label
                        color: ui.textDim
                        font.pixelSize: ui.smallFontSize
                    }

                    Flow {
                        width: parent.width

                        Repeater {
                            model: Screens.all.filter(each => each.kind === group.modelData.kind)

                            delegate: Item {
                                id: cell

                                required property var modelData

                                width: list.cell
                                height: card.implicitHeight + 12

                                EditorScreenCard {
                                    id: card

                                    width: parent.width - 10
                                    height: implicitHeight

                                    look: cell.modelData.id
                                    name: cell.modelData.name
                                    isCurrent: settings.screenLook === cell.modelData.id
                                    live: root.live
                                    onClicked: settings.screenLook = cell.modelData.id
                                    onOpened: screenShow.show()
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
