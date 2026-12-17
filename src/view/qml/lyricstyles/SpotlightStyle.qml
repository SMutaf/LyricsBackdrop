import QtQuick

// Three lines, the middle one in the light: the line before small and faint
// above, the line being sung large in the middle of the box, the next one
// small and faint below.
//
// When the line changes nothing is swapped: the line that was waiting below
// rises into the middle and grows as it does, the one that was being sung
// rises and shrinks into the place above, the one above goes, and the next
// fades in below. Each line is the same item the whole way, so the eye can
// follow it from waiting to sung to gone.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property bool moving: root.host !== null && root.host.animationsEnabled && root.words.durationMs > 0

    // The lines either side are drawn at the same size and shrunk, so a line
    // growing into the middle is the same words getting larger.
    readonly property real small: root.words ? Math.max(0.3, root.words.inactiveScale * 0.62) : 0.5
    readonly property real gap: root.words ? Math.max(root.words.lineSpacingPx, root.words.fontSizePx * 0.35) : 10

    // Bumped whenever a line's height changes, so that the places, which
    // depend on the heights, are worked out again.
    property int measured: 0

    function heightOf(index) {
        void root.measured;
        const item = index >= 0 && index < repeater.count ? repeater.itemAt(index) : null;
        return item ? item.height : 0;
    }

    function placeOf(distance) {
        const middle = root.heightOf(root.activeIndex);
        const top = (root.height - middle) / 2;
        if (distance === 0) {
            return top;
        }
        if (distance < 0) {
            let y = top;
            for (let step = -1; step >= distance; --step) {
                y -= root.gap + root.heightOf(root.activeIndex + step) * root.small;
            }
            return y;
        }
        let y = top + middle + root.gap;
        for (let step = 1; step < distance; ++step) {
            y += root.heightOf(root.activeIndex + step) * root.small + root.gap;
        }
        return y;
    }

    Repeater {
        id: repeater

        model: root.lyrics ? root.lyrics.lines : []

        delegate: StyledLine {
            id: line

            required property string modelData
            required property int index

            readonly property int distance: line.index - root.activeIndex

            width: root.width
            visible: Math.abs(line.distance) <= 2

            words: root.words
            text: line.modelData
            color: line.distance === 0 ? root.host.activeColor : root.words.inactiveColor
            pixelSize: Math.round(root.words.fontSizePx * 1.3 * root.words.activeScale)
            // The line in the light is never taller than the box.
            room: root.height
            weight: line.distance === 0 ? Math.min(900, root.words.fontWeight + 100) : root.words.fontWeight

            onHeightChanged: root.measured += 1

            transformOrigin: root.words.textAlignment === "left" ? Item.TopLeft
                             : (root.words.textAlignment === "right" ? Item.TopRight : Item.Top)

            y: root.placeOf(line.distance)
            scale: line.distance === 0 ? 1.0 : root.small
            opacity: line.distance === 0 ? 1.0
                     : (Math.abs(line.distance) === 1 ? root.words.inactiveOpacity : 0.0)

            Behavior on y {
                enabled: root.moving
                NumberAnimation { duration: root.words.durationMs; easing.type: root.host.easingType }
            }
            Behavior on scale {
                enabled: root.moving
                NumberAnimation { duration: root.words.durationMs; easing.type: root.host.easingType }
            }
            Behavior on opacity {
                enabled: root.moving
                NumberAnimation { duration: root.words.durationMs; easing.type: Easing.OutQuad }
            }
            Behavior on color {
                enabled: root.moving
                ColorAnimation { duration: root.words.durationMs }
            }
        }
    }
}
