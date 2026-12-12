import QtQuick

// Two rows, the way a desktop lyrics bar shows them: the upper row against
// the left, the lower against the right, and the song taking turns between
// them.
//
// The line being sung is lit on its row; the other row already holds the
// line that comes next, dim. When the song reaches it, that row lights and
// the row that was lit goes dim and changes to the line after -- so the eye
// always knows where the next words are before they are sung.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property bool moving: root.host !== null && root.host.animationsEnabled && root.words.durationMs > 0

    function lineAt(index) {
        return root.lyrics && index >= 0 && index < root.lyrics.lines.length ? root.lyrics.lines[index] : "";
    }

    readonly property real gap: root.words ? Math.max(root.words.lineSpacingPx, root.words.fontSizePx * 0.4) : 10

    component Lane: Item {
        id: lane

        // Which of the two rows: nought above, one below.
        property int which: 0

        readonly property bool lit: root.activeIndex % 2 === lane.which
        readonly property string wanted: lane.lit ? root.lineAt(root.activeIndex)
                                                  : root.lineAt(root.activeIndex + 1)
        property string shown: ""

        // A row that changes its words fades them out and in; a row that
        // only lights keeps them.
        onWantedChanged: {
            if (!root.moving || lane.shown === "") {
                lane.shown = lane.wanted;
                return;
            }
            swap.restart();
        }
        Component.onCompleted: lane.shown = lane.wanted

        SequentialAnimation {
            id: swap

            NumberAnimation { target: label; property: "opacity"; to: 0.0; duration: Math.round(root.words.durationMs * 0.35) }
            ScriptAction { script: lane.shown = lane.wanted }
            NumberAnimation { target: label; property: "opacity"; to: 1.0; duration: Math.round(root.words.durationMs * 0.65) }
        }

        width: root.width * 0.86
        height: label.height
        x: lane.which === 0 ? 0 : root.width - lane.width

        StyledLine {
            id: label

            width: parent.width
            words: Object.assign({}, root.words, {
                textAlignment: lane.which === 0 ? "left" : "right",
                maxWrappedRows: 2
            })
            text: lane.shown
            color: lane.lit ? root.host.activeColor : root.words.inactiveColor
            pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)

            transformOrigin: lane.which === 0 ? Item.Left : Item.Right
            scale: lane.lit ? 1.0 : root.words.inactiveScale

            Behavior on color {
                enabled: root.moving
                ColorAnimation { duration: root.words.durationMs }
            }
            Behavior on scale {
                enabled: root.moving
                NumberAnimation { duration: root.words.durationMs; easing.type: root.host.easingType }
            }
        }

        opacity: lane.lit ? 1.0 : root.words.inactiveOpacity

        Behavior on opacity {
            enabled: root.moving
            NumberAnimation { duration: root.words.durationMs }
        }
    }

    Lane {
        which: 0
        y: root.height / 2 - height - root.gap / 2
    }

    Lane {
        which: 1
        y: root.height / 2 + root.gap / 2
    }
}
