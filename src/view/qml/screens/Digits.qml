import QtQuick

// Two digits, each in its own half and each exactly as high as the room, so
// nothing shifts when a minute passes.
Item {
    id: root

    property string text
    property string face
    property int weight: 700
    property color color: "white"
    // How much wider than it is drawn a digit may be.
    property real stretch: 1

    FontMetrics {
        id: rule
        font.family: root.face
        font.weight: root.weight
        font.pixelSize: 200
    }

    Repeater {
        model: 2

        delegate: Text {
            id: digit

            required property int index

            readonly property real cell: root.width / 2
            readonly property rect ink: rule.font.pixelSize === 200 ? rule.tightBoundingRect(digit.text) : Qt.rect(0, 0, 1, 1)
            readonly property real tall: root.height / Math.max(1, digit.ink.height)
            readonly property real across: Math.min(digit.cell * 0.94 / Math.max(1, digit.ink.width), digit.tall * root.stretch)

            text: root.text.charAt(digit.index)
            color: root.color
            font: rule.font
            renderType: Text.CurveRendering

            x: digit.cell * (digit.index + 0.5) - (digit.ink.x + digit.ink.width / 2) * digit.across
            y: -(digit.baselineOffset + digit.ink.y) * digit.tall
            transform: Scale { xScale: digit.across; yScale: digit.tall }
        }
    }
}
