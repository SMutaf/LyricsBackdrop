import QtQuick
import QtQuick.Effects

// The words as a list with depth: the line being sung sharp and full size,
// the others smaller, fainter and further out of focus the further away they
// are, as if the list stood in a shallow depth of field.
//
// When the line changes the list moves up, but not all at once: each line
// sets off a moment after the one before it, the near ones first, so the list
// ripples into place rather than sliding as a block. That ripple, and the
// focus falling off with distance, are what this style is.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0

    // Where in the box the line being sung is held.
    readonly property real holdAt: root.host ? root.words.linesAbove * root.host.rowHeight : 0

    readonly property bool moving: root.host !== null && root.host.animationsEnabled && root.words.durationMs > 0

    // Puts the list where it belongs. Each line is first moved back to where
    // it was, and then sets off for where it now is, the further from the
    // line being sung the later.
    function place(animated) {
        const item = repeater.count > 0 ? repeater.itemAt(Math.min(root.activeIndex, repeater.count - 1)) : null;
        // Never so low that the line being sung runs out past the foot of
        // the box, whatever room the lines above it were promised.
        const hold = item ? Math.min(root.holdAt, Math.max(0, root.height - item.height * root.words.activeScale))
                          : root.holdAt;
        const target = item ? hold - item.y : hold;
        const delta = target - column.y;
        column.y = target;
        if (!animated || Math.abs(delta) < 0.5) {
            return;
        }
        for (let i = 0; i < repeater.count; ++i) {
            const line = repeater.itemAt(i);
            if (line) {
                line.follow(delta);
            }
        }
    }

    onActiveIndexChanged: root.place(root.moving)
    onHoldAtChanged: root.place(false)
    onHeightChanged: root.place(false)
    Component.onCompleted: root.place(false)

    Column {
        id: column

        width: parent.width
        spacing: root.words ? root.words.lineSpacingPx : 0

        onHeightChanged: root.place(false)

        Repeater {
            id: repeater

            model: root.lyrics ? root.lyrics.lines : []

            delegate: Item {
                id: row

                required property string modelData
                required property int index

                readonly property int distance: row.index - root.activeIndex
                readonly property int away: Math.abs(row.distance)
                readonly property bool near: row.away <= Math.max(root.words.linesAbove, root.words.linesBelow) + 1

                // How far this line still has to travel.
                property real lag: 0

                function follow(delta) {
                    settle.stop();
                    row.lag -= delta;
                    settle.from = row.lag;
                    settle.duration = root.words.durationMs + Math.min(5, row.away) * 70;
                    settle.start();
                }

                NumberAnimation {
                    id: settle

                    target: row
                    property: "lag"
                    to: 0
                    easing.type: root.host.easingType
                }

                width: column.width
                height: line.height

                // Where it is in the box right now, to fade it at the edges.
                readonly property real placedAt: column.y + row.y + row.lag
                readonly property real edge: {
                    const fade = Math.max(1, root.words.edgeFadePx);
                    const fromTop = row.placedAt + row.height * 0.5;
                    const fromBottom = root.height - fromTop;
                    return Math.max(0, Math.min(1, Math.min(fromTop, fromBottom) / fade));
                }

                transform: Translate { y: row.lag }

                // How faint it is for being away from the line sung, eased when
                // that changes; the fade at the edges follows the line as it
                // moves. Eased together, the easing started over on every frame
                // of the move, and the line sung took seconds to come up.
                property real faint: row.distance === 0 ? 1.0
                                     : Math.max(0.1, root.words.inactiveOpacity * (1.0 - 0.16 * (row.away - 1)))

                opacity: row.edge * row.faint

                Behavior on faint {
                    enabled: root.moving
                    NumberAnimation { duration: root.words.durationMs; easing.type: Easing.OutQuad }
                }

                StyledLine {
                    id: line

                    width: parent.width
                    // Far lines keep their room in the list but draw nothing.
                    visible: row.near
                    words: root.words
                    text: row.modelData
                    color: row.distance === 0 ? root.host.activeColor : root.words.inactiveColor
                    room: root.height / Math.max(1, root.words.activeScale)

                    transformOrigin: root.words.textAlignment === "left" ? Item.Left
                                     : (root.words.textAlignment === "right" ? Item.Right : Item.Center)
                    scale: row.distance === 0 ? root.words.activeScale : root.words.inactiveScale

                    Behavior on scale {
                        enabled: root.moving
                        NumberAnimation { duration: root.words.durationMs; easing.type: root.host.easingType }
                    }

                    // Out of focus by how far away it is; not drawn through the
                    // blur at all once it is sharp.
                    property real focusLoss: Math.min(1.0, row.away * 0.22)

                    Behavior on focusLoss {
                        enabled: root.moving
                        NumberAnimation { duration: root.words.durationMs; easing.type: Easing.OutQuad }
                    }

                    layer.enabled: line.focusLoss > 0.01
                    layer.effect: MultiEffect {
                        blurEnabled: true
                        blur: line.focusLoss
                        blurMax: 20
                    }
                }
            }
        }
    }
}
