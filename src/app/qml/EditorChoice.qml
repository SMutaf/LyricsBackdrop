import QtQuick

// One of a handful of named values, shown as the handful rather than hidden
// behind a list that has to be opened.
//
// Nothing here drops down. A menu inside a scrolling panel is a menu that
// gets clipped by the panel, and every choice in this schema is short enough
// to lay out flat and read at a glance.
Item {
    id: root

    property var options: []
    property string value: ""

    signal chosen(string value)

    implicitHeight: flow.implicitHeight

    EditorPalette { id: ui }

    Flow {
        id: flow

        width: parent.width
        spacing: 6

        Repeater {
            model: root.options

            delegate: Rectangle {
                id: chip

                required property string modelData

                readonly property bool current: chip.modelData === root.value

                width: text.implicitWidth + 20
                height: 28
                radius: 6

                color: {
                    if (chip.current) {
                        return ui.accentDim;
                    }
                    return area.containsMouse ? ui.hover : ui.raised;
                }

                border.width: 1
                border.color: chip.current ? ui.accent : ui.line

                Behavior on color {
                    ColorAnimation { duration: 90 }
                }

                Text {
                    id: text

                    anchors.centerIn: parent

                    text: chip.modelData
                    color: chip.current ? ui.text : ui.textDim
                    font.pixelSize: ui.smallFontSize
                }

                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.chosen(chip.modelData)
                }
            }
        }
    }
}
