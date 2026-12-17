import QtQuick

import lw.view

// A soft shadow under a square or a disc.
//
// Where the renderer can run a shader of ours, it is the distance to the
// shape itself turned into a falloff: one smooth gradient with no edge
// anywhere in it, and one quad to draw.
//
// Where it cannot — the software renderer, which is what a machine with no
// usable graphics device falls back to — a blur is a pass over the screen
// and there is nothing to make one with. So it is a handful of rounded
// shapes instead, each a little larger, a little lower and a little fainter
// than the one before it. Where they overlap they add up to something dark,
// and at the edge only the faintest of them is left. From a step away that
// is a shadow, and it is five rectangles rather than a pass over the screen.
//
// Either way it stands behind whatever cast it and is the same size as that
// thing, so only what reaches past the edges is ever seen.
Item {
    id: root

    // How dark it is, from nothing at all to as dark as it goes.
    property real strength: 0.5

    // Its colour: black, or a dark tone of what it falls on.
    property color tone: "black"

    // How far past the edges it reaches, as a share of the width, and how
    // far down it falls.
    property real spread: 0.07
    property real drop: 0.035

    // The corner of the thing standing in front of it, as a share of the
    // width. Half of it is a circle.
    property real corner: 0.0

    // How many shapes the stacked one is made of. More is smoother and costs
    // one more rectangle each; five is already more than the eye asks for.
    readonly property int steps: 5

    readonly property bool shaders: Renderer.allowed
                                    && GraphicsInfo.api !== GraphicsInfo.Unknown
                                    && GraphicsInfo.api !== GraphicsInfo.Software
                                    && GraphicsInfo.api !== GraphicsInfo.Null

    visible: root.strength > 0.01

    ShaderEffect {
        // Drawn over the room the shadow needs as well as over the shape,
        // because what is seen of a shadow is what reaches past the edges.
        x: -root.width * root.spread
        y: -root.height * root.spread
        width: root.width * (1 + 2 * root.spread)
        height: root.height * (1 + 2 * root.spread)

        visible: root.shaders

        fragmentShader: root.shaders ? "qrc:/lw/view/shadow.frag.qsb" : ""

        property real strength: root.strength
        property real spread: root.spread / (1 + 2 * root.spread)
        property real drop: root.drop
        property real corner: root.corner
        property color tone: root.tone
    }

    Repeater {
        model: root.shaders ? 0 : root.steps

        Rectangle {
            required property int index

            // The largest is the faintest and the furthest out, so the
            // shadow is darkest where the thing meets it.
            readonly property real along: (index + 1) / root.steps

            width: root.width * (1 + root.spread * along)
            height: root.height * (1 + root.spread * along)

            x: (root.width - width) / 2
            y: (root.height - height) / 2 + root.height * root.drop * along

            radius: root.corner * width

            color: Qt.rgba(root.tone.r, root.tone.g, root.tone.b, root.strength * 0.14)
        }
    }
}
