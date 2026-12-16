import QtQuick

// One row of words stretched to fill the space it is given, wider or taller
// than the face was drawn, the way a poster sets a word to the edges.
//
// Measured by the ink rather than the line: capitals have no descenders, and
// a row sized by its line would leave a band of nothing under every one.
// How far a row may be pulled out of shape is bounded, so a short word is
// wide but still a word and a long one narrow but still readable.
Item {
    id: slot

    property string text
    property color color: "white"
    property string family: "Oswald"
    property int weight: Font.Bold
    property int edge: Text.Normal
    property color edgeColor: "black"

    // How much of the slot the ink covers, and how far it may be stretched
    // across (widest) or squeezed (narrowest) against its own shape.
    property real fill: 0.94
    property real narrowest: 0.5
    property real widest: 2.6

    TextMetrics {
        id: ink
        font: label.font
        text: slot.text.toUpperCase()
    }

    readonly property rect inkBox: ink.tightBoundingRect
    readonly property real fitX: slot.inkBox.width > 0 ? slot.width * slot.fill / slot.inkBox.width : 1
    readonly property real fitY: slot.inkBox.height > 0 ? slot.height * slot.fill / slot.inkBox.height : 1
    readonly property real scaleX: slot.fitX / slot.fitY > slot.widest ? slot.fitY * slot.widest : slot.fitX
    readonly property real scaleY: slot.fitX / slot.fitY < slot.narrowest ? slot.fitX / slot.narrowest : slot.fitY

    Text {
        id: label
        objectName: "lineLabel"

        text: slot.text
        color: slot.color
        font.family: slot.family
        font.weight: slot.weight
        font.pixelSize: 120
        font.capitalization: Font.AllUppercase
        style: slot.edge
        styleColor: slot.edgeColor

        x: (slot.width - slot.inkBox.width * slot.scaleX) / 2 - slot.inkBox.x * slot.scaleX
        y: (slot.height - slot.inkBox.height * slot.scaleY) / 2
           - (label.baselineOffset + slot.inkBox.y) * slot.scaleY

        transform: Scale {
            xScale: slot.scaleX
            yScale: slot.scaleY
        }
    }
}
