import QtQuick

// As much of a bar as has been played: laid over the bar, as wide as all of it.
//
// A bar goes on a few pixels in a second, and drawn to whole ones it would go
// on in ticks. So its last pixel comes in little by little, and the rest stays
// as sharp as it was.
Item {
    id: fill

    property real share: 0
    property color color: "#ffffff"

    // Never shorter than this, for a bar that shows where it begins.
    property real least: 0

    readonly property real reach: Math.max(fill.least, fill.width * Math.max(0, Math.min(1, fill.share)))
    readonly property int whole: Math.floor(fill.reach)

    Rectangle {
        width: fill.whole
        height: fill.height
        color: fill.color
    }
    Rectangle {
        x: fill.whole
        width: 1
        height: fill.height
        color: fill.color
        opacity: fill.reach - fill.whole
    }
}
