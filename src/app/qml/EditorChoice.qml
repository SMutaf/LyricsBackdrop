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

                width: text.implicitWidth + 30
                height: 26
                radius: 4

                border.width: 1
                border.color: key.current ? Qt.darker(ui.accent, 1.6) : "#0b0e12"

                gradient: Gradient {
                    GradientStop { position: 0.0; color: key.current ? "#4a3d1c" : (area.containsMouse ? "#323c4c" : "#2a3340") }
                    GradientStop { position: 1.0; color: key.current ? "#2f2714" : "#1b212b" }
                }

                EditorLed {
                    anchors.left: parent.left
                    anchors.leftMargin: 8
                    anchors.verticalCenter: parent.verticalCenter
                    width: 6
                    height: 6
                    on: key.current
                    colour: ui.accent
                }

                Text {
                    id: text

                    anchors.left: parent.left
                    anchors.leftMargin: 20
                    anchors.verticalCenter: parent.verticalCenter

                    text: key.modelData
                    color: key.current ? ui.accent : ui.textDim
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
