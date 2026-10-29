import QtQuick

// A soft shadow without a shader.
//
// A blur is a pass over the screen and wants a shader, and this has to be
// drawn on machines that have none. So it is a handful of rounded shapes
// instead, each a little larger, a little lower and a little fainter than
// the one before it: where they overlap they add up to something dark, and
// at the edge there is only the faintest of them. From a step away that is
// a shadow, and it is five rectangles rather than a pass over the screen.
//
// It stands behind whatever cast it and is the same size as that thing, so
// only what reaches past the edges is ever seen.
Item {
    id: root

    // How dark it is, from nothing at all to as dark as it goes.
    property real strength: 0.5

    // How far past the edges it reaches, as a share of the width, and how
    // far down it falls.
    property real spread: 0.07
    property real drop: 0.035

    // The corner of the thing standing in front of it, as a share of the
    // width. Half of it is a circle.
    property real corner: 0.0

    // How many shapes it is made of. More is smoother and costs one more
    // rectangle each; five is already more than the eye asks for.
    readonly property int steps: 5

    visible: root.strength > 0.01

    Repeater {
        model: root.steps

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

            color: Qt.rgba(0, 0, 0, root.strength * 0.14)
        }
    }
}
