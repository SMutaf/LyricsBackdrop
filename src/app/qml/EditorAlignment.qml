import QtQuick

// How the words line up inside their box: three buttons showing what each
// one does, drawn as lines of text rather than named.
Item {
    id: root

    property var options: []
    property string value: ""

    // What is being chosen, for a screen reader to say before each of them.
    property string says: ""

    signal chosen(string value)

    implicitHeight: 34

    EditorPalette { id: ui }

    Row {
        spacing: 6

        Repeater {
            model: root.options

            delegate: Rectangle {
                id: button

                required property string modelData

                readonly property bool current: button.modelData === root.value

                width: 46
                height: 34
                radius: ui.radius

                color: button.current ? ui.selected : (area.containsMouse ? ui.hover : "transparent")
                border.width: 1
                border.color: button.current ? ui.accent : ui.line

                Behavior on color {
                    ColorAnimation { duration: 90 }
                }

                // Four lines of imaginary text, lined up the way this button
                // would line up the real ones.
                Column {
                    anchors.centerIn: parent
                    spacing: 3

                    Repeater {
                        model: [1.0, 0.62, 0.85, 0.5]

                        delegate: Rectangle {
                            required property real modelData

                            width: 24 * modelData
                            height: 2
                            radius: 1

                            x: {
                                if (button.modelData === "left") {
                                    return 0;
                                }
                                if (button.modelData === "right") {
                                    return 24 - width;
                                }
                                return (24 - width) / 2;
                            }

                            color: button.current ? ui.accent : ui.textDim
                        }
                    }
                }

                EditorPress {
                    id: area

                    anchors.fill: parent
                    says: root.says + " " + button.modelData
                    choice: true
                    current: button.current
                    onClicked: root.chosen(button.modelData)
                }
            }
        }
    }
}
