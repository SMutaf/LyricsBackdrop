import QtQuick

import "screens.js" as Screens

// A line set in rows round one height, as large as there is room for. The rows
// can each be moved, cut or faded by whoever uses them.
Item {
    id: root

    property string text
    property string face
    property int weight: 600
    property real size: 120
    property real room: 1000
    property real tall: 0
    property int most: 4
    property real lead: 1.14
    // The letters a little closer, for a face drawn for small sizes.
    property real tight: 0
    property color color: "white"

    // Where the rows stand: from the left at nothing, round it when centred.
    property bool centred: false

    readonly property alias set: root.block
    // The rule's own font is asked first, so that this is worked out again once the
    // face is known.
    readonly property var block: root.text === "" || rule.font.pixelSize !== 200 ? ({ size: root.size, lead: root.size, rows: [], w: 0, h: 0 })
        : Screens.blockOf(rule, root.text, { size: root.size, width: root.room, high: root.tall, most: root.most, lead: root.lead })

    // What a row does as it comes and goes: how far down it is, how much of it
    // is seen, and whether it is cut to its own place.
    property var drop: null
    property bool cut: false
    property real cutFrom: 0
    property real cutTo: 1
    property bool cutAcross: false

    // Made ready a row at a time, a frame each, for a line that is not on yet:
    // large letters take a moment to make.
    property bool ahead: false
    property int made: 99

    onBlockChanged: root.made = 0

    FrameAnimation {
        running: root.ahead && root.made < root.block.rows.length
        onTriggered: ++root.made
    }

    FontMetrics {
        id: rule
        font.family: root.face
        font.weight: root.weight
        font.pixelSize: 200
        font.letterSpacing: root.tight * 200
        font.variableAxes: Screens.cutOf(root.face, root.weight)
    }

    Repeater {
        model: root.block.rows

        delegate: Item {
            id: row

            required property int index
            required property var modelData

            readonly property real base: Screens.baseOf(root.block, 0, row.index)
            readonly property real size: root.block.size

            x: (root.centred ? -row.modelData.w / 2 : 0) - row.size * 0.08
            y: row.base - row.size
            width: row.modelData.w + row.size * 0.2
            height: row.size * 1.34
            clip: root.cut
            visible: !root.ahead || row.index < root.made

            Text {
                x: row.size * 0.08
                y: row.size - baselineOffset + (root.drop !== null ? root.drop(row.index, root.block.lead) : 0)
                text: row.modelData.text
                color: root.color
                font.family: root.face
                font.weight: root.weight
                font.pixelSize: row.size
                font.letterSpacing: root.tight * row.size
                font.variableAxes: Screens.cutOf(root.face, root.weight)
                renderType: Text.CurveRendering
            }
        }
    }
}
