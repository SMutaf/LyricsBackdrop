import QtQuick

// One of a handful of values, each shown as a picture of what it looks
// like: for a choice whose names say little until it is seen, such as how a
// row of the spectrum is drawn.
//
// The pictures are made ahead of time, like the gallery's, and kept beside
// it under previews/<folder>/<option>.jpg. An option may be in a folder of its own there,
// and is called by what comes after it.
Item {
    id: root

    property var options: []
    property string value: ""

    // What is being chosen, for a screen reader to say before each of them.
    property string says: ""

    // Where the pictures are, under the gallery's pictures.
    property string folder: ""

    // How high they are for their width.
    property real shape: 1 / 3

    signal chosen(string value)

    implicitHeight: grid.implicitHeight

    EditorPalette { id: ui }

    Flow {
        id: grid

        width: parent.width
        spacing: 6

        Repeater {
            model: root.options

            delegate: Rectangle {
                id: tile

                required property string modelData

                readonly property bool current: tile.modelData === root.value

                width: (grid.width - grid.spacing) / 2
                height: picture.height + caption.height + 10
                radius: ui.radius
                color: area.containsMouse && !tile.current ? ui.hover : "transparent"
                border.width: tile.current ? 2 : 1
                border.color: tile.current ? ui.accent : ui.line

                Image {
                    id: picture

                    x: 4
                    y: 4
                    width: parent.width - 8
                    height: Math.round(width * root.shape)
                    source: "qrc:/lw/app/previews/" + root.folder + "/" + tile.modelData + ".jpg"
                    fillMode: Image.PreserveAspectCrop
                    asynchronous: true
                    smooth: true
                }

                Text {
                    id: caption

                    anchors.top: picture.bottom
                    anchors.topMargin: 3
                    anchors.horizontalCenter: parent.horizontalCenter

                    readonly property string name: tile.modelData.split("/").pop()

                    text: caption.name.charAt(0).toUpperCase() + caption.name.slice(1)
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
                    onClicked: root.chosen(tile.modelData)
                }
            }
        }
    }
}
