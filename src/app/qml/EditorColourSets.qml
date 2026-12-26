import QtQuick

// One of a few sets of colours that go together, each shown as a box with its colours in
// it: for what is made of more of them than anybody wants to match one by one.
Item {
    id: root

    // Each with a name of its own, what it is called and its colours.
    property var sets: []
    property string value: ""

    // What is being chosen, for a screen reader to say before each of them.
    property string says: ""

    signal chosen(string value)

    implicitHeight: grid.implicitHeight

    EditorPalette { id: ui }

    Grid {
        id: grid

        width: parent.width
        columns: 3
        spacing: 6

        Repeater {
            model: root.sets.length

            delegate: Rectangle {
                id: tile

                required property int index
                readonly property var set: root.sets[tile.index] || ({ id: "", name: "", colours: [] })
                readonly property bool current: tile.set.id === root.value
                // Kept as text, so that they are not all made anew for the same ones.
                readonly property string colours: tile.set.colours.join(" ")

                objectName: "colourSet-" + tile.set.id
                width: (grid.width - 2 * grid.spacing) / 3
                height: strips.height + caption.height + 17
                radius: ui.radius
                color: area.containsMouse && !tile.current ? ui.hover : "transparent"
                border.width: tile.current ? 2 : 1
                border.color: tile.current ? ui.accent : ui.line

                Row {
                    id: strips

                    x: 8
                    y: 8
                    width: parent.width - 16
                    height: 34
                    spacing: 3

                    Repeater {
                        model: tile.colours === "" ? [] : tile.colours.split(" ")

                        delegate: Rectangle {
                            required property string modelData
                            readonly property int count: tile.colours.split(" ").length

                            width: (strips.width - (count - 1) * strips.spacing) / count
                            height: strips.height
                            radius: 3
                            color: modelData
                            border.width: 1
                            border.color: ui.line
                        }
                    }
                }

                Text {
                    id: caption

                    anchors.top: strips.bottom
                    anchors.topMargin: 4
                    anchors.horizontalCenter: parent.horizontalCenter

                    text: tile.set.name
                    color: tile.current ? ui.accent : ui.textDim
                    font.pixelSize: ui.smallFontSize
                    font.weight: tile.current ? Font.DemiBold : Font.Normal
                }

                EditorPress {
                    id: area

                    anchors.fill: parent
                    says: root.says + " " + caption.text
                    choice: true
                    current: tile.current
                    onClicked: root.chosen(tile.set.id)
                }
            }
        }
    }
}
