import QtQuick

// Where the box of words sits, as nine places on a screen rather than nine
// words in a row.
//
// Each cell is a little screen with a mark in it showing where the words
// would go. Somebody deciding where to put their lyrics is picking a place,
// not reading a list, and a picture of the answer is quicker than its name.
Item {
    id: root

    property var options: []
    property string value: ""

    // What is being chosen, for a screen reader to say before each of them.
    property string says: ""

    signal chosen(string value)

    readonly property int columns: 3
    readonly property real cell: Math.min(86, (width - spacing * (columns - 1)) / columns)
    readonly property int spacing: 6

    // How far in from the edge of a cell the mark sits. The mark has to be
    // small enough against the cell that moving it from one corner to
    // another is obvious at a glance.
    readonly property int inset: 7

    implicitHeight: grid.implicitHeight

    EditorPalette { id: ui }

    Grid {
        id: grid

        columns: root.columns
        spacing: root.spacing

        Repeater {
            model: root.options

            delegate: Rectangle {
                id: cell

                required property string modelData
                required property int index

                readonly property bool current: cell.modelData === root.value

                // Which corner of the little screen the mark goes in, which
                // is the same as where this cell sits in the grid.
                readonly property int column: index % root.columns
                readonly property int row: Math.floor(index / root.columns)

                width: root.cell
                height: root.cell * 0.62
                radius: ui.radius

                color: cell.current ? ui.selected : (area.containsMouse ? ui.hover : "transparent")
                border.width: 1
                border.color: cell.current ? ui.accent : ui.line

                Behavior on color {
                    ColorAnimation { duration: 90 }
                }

                // The words, as a bar in the corner they would sit in.
                Rectangle {
                    width: parent.width * 0.34
                    height: 4
                    radius: 2

                    x: root.inset
                       + (parent.width - width - root.inset * 2) * (cell.column / 2)
                    y: root.inset
                       + (parent.height - height - root.inset * 2) * (cell.row / 2)

                    color: cell.current ? ui.accent : ui.textDim
                }

                EditorPress {
                    id: area

                    anchors.fill: parent
                    says: root.says + " " + cell.modelData
                    choice: true
                    current: cell.current
                    onClicked: root.chosen(cell.modelData)
                }
            }
        }
    }
}
