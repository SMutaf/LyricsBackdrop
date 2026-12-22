import QtQuick
import QtQuick.Effects

// The cards' own shadow, for things that are not cards but lie on the
// desktop as the cards do: the same two shadows LyricCard throws, made the
// same way and to the same measures.
//
//   a soft one, as dark as the amount asks, blurred over six hundredths of
//   the thing's height and fallen two hundredths of it
//   and, blended, a tight darker one where the thing meets the desktop
//
// both in the tone given, which for a blended card is the wallpaper's own
// darkest colour. It is cast by a rounded rectangle the size of this item,
// and drawn under whatever is put over it.
//
// The effect keeps the size it was first drawn at, so it is made again
// once the item has settled at a new size; an item that changes size all
// the time, such as a sheet being folded, should keep this at one size and
// scale it instead.
Item {
    id: root

    property color tone: "black"
    // How dark, as the card's Shadow setting: from none to one.
    property real amount: 0.6
    property bool blending: false
    property real radius: 0
    // The shadow alone, for a thing that does not cover all of its place: what
    // casts it is otherwise there in black under the thing.
    property bool alone: false
    // The height the measures are shares of, in this item's own units.
    property real basis: root.height

    // How much of the effect's full blur to use so that it reaches a given
    // share of the basis. Its own reach stays at its largest: changed while
    // it runs, the blur is lost.
    function blurShare(share) {
        return Math.max(0.05, Math.min(1, root.basis * share / 64));
    }

    Rectangle {
        id: shape
        anchors.fill: parent
        radius: root.radius
        color: "black"
    }
    ShaderEffectSource {
        id: shapeSource
        anchors.fill: parent
        sourceItem: shape
        hideSource: true
        live: true
        smooth: true
        visible: false
    }

    property string settledSize: ""
    Timer {
        id: settle
        interval: 150
        onTriggered: root.settledSize = root.width + "x" + root.height
    }
    onWidthChanged: settle.restart()
    onHeightChanged: settle.restart()
    Component.onCompleted: root.settledSize = root.width + "x" + root.height

    Repeater {
        model: root.settledSize !== "" && root.width > 0 && root.height > 0 ? [root.settledSize] : []

        Item {
            anchors.fill: parent

            component Alone: MultiEffect {
                required property real share

                width: root.width
                height: root.height
                source: shapeSource
                autoPaddingEnabled: true
                colorization: 1
                colorizationColor: root.tone
                blurEnabled: true
                blurMax: 64
                blur: root.blurShare(share)
            }
            Alone {
                visible: root.alone && root.amount > 0
                share: 0.06
                y: Math.round(root.basis * 0.02)
                opacity: root.amount * (root.blending ? 0.95 : 0.8)
            }
            Alone {
                visible: root.alone && root.blending && root.amount > 0
                share: 0.02
                y: Math.max(1, Math.round(root.basis * 0.004))
                opacity: 0.6
            }

            MultiEffect {
                anchors.fill: parent
                visible: !root.alone && root.amount > 0
                source: shapeSource
                autoPaddingEnabled: true
                shadowEnabled: true
                shadowColor: root.tone
                shadowOpacity: root.amount * (root.blending ? 0.95 : 0.8)
                shadowBlur: root.blurShare(0.06)
                blurMax: 64
                shadowVerticalOffset: Math.round(root.basis * 0.02)
            }
            MultiEffect {
                anchors.fill: parent
                visible: !root.alone && root.blending && root.amount > 0
                source: shapeSource
                autoPaddingEnabled: true
                shadowEnabled: true
                shadowColor: root.tone
                shadowOpacity: 0.6
                shadowBlur: root.blurShare(0.02)
                blurMax: 64
                shadowVerticalOffset: Math.max(1, Math.round(root.basis * 0.004))
            }
        }
    }
}
