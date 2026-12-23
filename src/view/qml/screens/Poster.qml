import QtQuick

import "screens.js" as Screens

// A line set as a poster: every row stretched as wide as the room, and all of
// them together as high.
Item {
    id: root

    property string text
    property string face: "Oswald"
    property int weight: 700
    property color color: "white"
    property real gap: 34
    // Cut out of a sheet, with bridges to hold the insides of the letters.
    property bool stencil: false

    readonly property var rows: rule.font.pixelSize === 200 && root.width > 1 && root.height > 1
                                ? Screens.posterOf(rule, root.text, root.width, root.height, root.gap) : []

    FontMetrics {
        id: rule
        font.family: root.face
        font.weight: root.weight
        font.pixelSize: 200
    }

    Repeater {
        model: root.rows

        delegate: Text {
            id: row

            required property var modelData

            readonly property rect ink: row.modelData.ink
            readonly property real tall: row.modelData.h / Math.max(1, row.ink.height)
            // As wide as the room, unless that would pull it out of shape.
            readonly property real across: Math.min(root.width / Math.max(1, row.ink.width), row.tall * 1.9)

            text: row.modelData.text
            color: root.color
            font: rule.font
            renderType: Text.CurveRendering

            x: -row.ink.x * row.across
            y: row.modelData.y - (row.baselineOffset + row.ink.y) * row.tall
            transform: Scale { xScale: row.across; yScale: row.tall }

            Repeater {
                model: root.stencil ? Screens.bridgesOf(rule, row.modelData.text) : []

                delegate: Rectangle {
                    required property var modelData

                    x: modelData.down ? modelData.x - width / 2 : modelData.x
                    y: row.baselineOffset + (modelData.down ? row.ink.y - 20 : -82)
                    width: modelData.down ? 9 / row.across : modelData.w
                    height: modelData.down ? row.ink.height + 40 : 9 / row.tall
                    color: "black"
                }
            }
        }
    }
}
