import QtQuick

// One row of words pulled out to the edges of its box, and no wider than letters
// can be and still be letters.
Item {
    id: root

    property string text
    property color color: "white"
    // Set at 200 pixels, and the ink of the words at that size.
    property font font
    property rect ink: Qt.rect(0, 0, 1, 1)

    readonly property real tall: root.height / Math.max(1, root.ink.height)
    readonly property real across: Math.min(root.width / Math.max(1, root.ink.width), root.tall * 1.9)

    Text {
        x: (root.width - root.ink.width * root.across) / 2 - root.ink.x * root.across
        y: -(baselineOffset + root.ink.y) * root.tall
        text: root.text
        color: root.color
        font: root.font
        renderType: Text.CurveRendering
        transform: Scale { xScale: root.across; yScale: root.tall }
    }
}
