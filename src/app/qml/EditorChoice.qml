import QtQuick

// One of a handful of named values, laid out as a row of keys with a lamp
// over each, the way a desk lets one of several inputs be picked: the one in
// use is lit.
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
        spacing: 5

        Repeater {
            model: root.options

            delegate: Rectangle {
                id: key

                required property string modelData

                readonly property bool current: key.modelData === root.value

                width: text.implicitWidth + 22
                height: 26
                radius: ui.radius

                color: key.current ? ui.accent : (area.containsMouse ? ui.hover : "transparent")
                border.width: key.current ? 0 : 1
                border.color: ui.line

                Text {
                    id: text

                    anchors.centerIn: parent

                    text: key.modelData
                    color: key.current ? ui.inkOnAccent : ui.textDim
                    font.pixelSize: ui.smallFontSize
                    font.weight: key.current ? Font.DemiBold : Font.Normal
                }

                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.chosen(key.modelData)
                }
            }
        }
    }
}
