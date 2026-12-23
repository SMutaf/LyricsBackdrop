import QtQuick

// Light, dark, or whatever the desktop is set to: the switch every site has
// in its corner, and here for the same reason.
Rectangle {
    id: root

    EditorPalette { id: ui }

    implicitWidth: row.implicitWidth + 6
    implicitHeight: 30

    radius: height / 2
    color: "transparent"
    border.width: 1
    border.color: ui.line

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 2

        Repeater {
            model: [
                { "id": "light", "label": "", "tip": qsTr("Light") },
                { "id": "dark", "label": "", "tip": qsTr("Dark") },
                { "id": "system", "label": qsTr("System"), "tip": qsTr("Follow the desktop") }
            ]

            delegate: Rectangle {
                id: key

                required property var modelData

                readonly property bool current: ui.mode === key.modelData.id

                width: key.modelData.label === "" ? 30 : name.implicitWidth + 18
                height: 24
                radius: height / 2

                color: key.current ? ui.accent : (area.containsMouse ? ui.hover : "transparent")

                // The sun and the moon, built of plain shapes whose colour is
                // bound rather than painted, so they are never left drawn in
                // the colour of the mode before.
                Item {
                    id: icon

                    anchors.centerIn: parent
                    width: 14
                    height: 14
                    visible: key.modelData.label === ""

                    readonly property color ink: key.current ? ui.inkOnAccent : ui.textDim

                    // The sun: a solid disc and eight short rays. A thin ring
                    // was lost on the dark key, and the chosen sun read as
                    // black on black.
                    Rectangle {
                        visible: key.modelData.id === "light"
                        anchors.centerIn: parent
                        width: 6
                        height: 6
                        radius: width / 2
                        color: icon.ink
                    }

                    Repeater {
                        model: key.modelData.id === "light" ? 8 : 0

                        delegate: Rectangle {
                            required property int index

                            x: icon.width / 2 - width / 2
                            y: icon.height / 2 - 7
                            width: 1.6
                            height: 2.4
                            radius: 0.8
                            color: icon.ink
                            antialiasing: true
                            transform: Rotation {
                                origin.x: 0.8
                                origin.y: 7
                                angle: index * 45
                            }
                        }
                    }

                    // The moon: a disc with another in the key's own colour
                    // laid over one side of it.
                    Rectangle {
                        visible: key.modelData.id === "dark"
                        anchors.centerIn: parent
                        width: 11
                        height: 11
                        radius: width / 2
                        color: icon.ink

                        Rectangle {
                            x: 4.3
                            y: -2.4
                            width: 9.2
                            height: 9.2
                            radius: width / 2
                            color: key.color.a > 0 ? key.color : ui.window
                        }
                    }
                }

                Text {
                    id: name

                    anchors.centerIn: parent
                    visible: key.modelData.label !== ""

                    text: key.modelData.label
                    color: key.current ? ui.inkOnAccent : ui.textDim
                    font.family: ui.monoFont
                    font.pixelSize: 10
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: ui.labelSpacing
                }

                EditorPress {
                    id: area

                    anchors.fill: parent
                    says: key.modelData.tip
                    choice: true
                    current: key.current
                    corner: key.radius
                    onClicked: settings.editorMode = key.modelData.id
                }
            }
        }
    }
}
