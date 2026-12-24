import QtQuick
import QtQuick.Effects

// A word on the stage of a style that follows the words, placed by its
// middle.
//
// The type is set at the size it is seen at rather than at the stage's own
// and enlarged with it, so its letters are as sharp as any other text; and it
// is edged or shaded the way the words' settings ask.
Item {
    id: root

    required property var sung
    property string text: ""
    property real size: 40
    property color color: root.sung.ink

    // How far out of focus, in the stage's units.
    property real blur: 0

    // Whether it wears the edge or the shade chosen for the words, for one
    // lying on the desktop rather than on something of the style's own.
    property bool dressed: true

    property color shade: root.look.shadowColor

    property string family: root.sung.family
    property int weight: root.sung.weight

    // Where the letters stand: how far under the middle their foot is, as a
    // share of the size.
    property real foot: 0.35

    readonly property var look: root.sung.words
    readonly property int px: Math.max(1, Math.round(root.size * root.sung.unit))
    readonly property bool shaded: root.dressed && root.look.textEffect === "shadow"
                                   && root.look.shadowOffsetPx > 0 && root.look.shadowOpacity > 0
    readonly property bool outlined: root.dressed && root.look.textEffect === "outline"

    visible: root.opacity > 0.003

    Item {
        id: letters

        width: main.width
        height: main.height
        x: -width * scale / 2
        y: (root.foot * root.px - main.baselineOffset) * scale
        scale: root.size / root.px
        transformOrigin: Item.TopLeft

        layer.enabled: root.sung.shaders && root.blur > 0.3
        layer.smooth: true
        layer.effect: MultiEffect {
            blurEnabled: true
            blurMax: 48
            blur: Math.min(1, root.blur * root.sung.unit * 1.7 / 48)
        }

        Text {
            visible: root.shaded
            x: root.look.shadowOffsetPx
            y: root.look.shadowOffsetPx
            opacity: root.look.shadowOpacity
            text: main.text
            font: main.font
            color: root.shade
        }

        Text {
            id: main
            objectName: "lineLabel"

            text: root.text
            color: root.color
            font.family: root.family
            font.weight: root.weight
            font.pixelSize: root.px
            style: root.outlined ? Text.Outline : Text.Normal
            styleColor: Qt.rgba(root.shade.r, root.shade.g, root.shade.b, root.look.shadowOpacity)
        }
    }
}
