import QtQuick

// One leaf of a flap clock: the lower half of what it said falls away to show the
// next, and the upper half comes down over it.
//
// Whatever is written on it is made four times, a half of each face, and only the
// two being turned are drawn while it turns.
Item {
    id: root

    property Component writing
    property string from
    property string to
    // How far it has turned.
    property real turn: 1
    property color hinge: "black"

    readonly property bool turning: root.turn > 0 && root.turn < 1
    readonly property real tilt: Math.cos(root.turn * Math.PI)
    readonly property real middle: root.height / 2

    component Half: Item {
        id: half

        property bool lower: false
        property string text
        property real squash: 1
        property real shade: 0

        width: root.width
        height: root.middle
        y: half.lower ? root.middle : 0
        clip: true
        transform: Scale { yScale: half.squash; origin.y: half.lower ? 0 : root.middle }

        Rectangle {
            y: half.lower ? -root.middle : 0
            width: root.width
            height: root.height
            radius: 20
            color: half.lower ? "#201e1c" : "#292624"

            Loader {
                anchors.fill: parent
                sourceComponent: root.writing
                onLoaded: item.text = Qt.binding(() => half.text)
            }
        }

        Rectangle {
            anchors.fill: parent
            color: "black"
            opacity: half.shade
            visible: opacity > 0
        }
    }

    Half {
        text: root.turning || root.turn >= 1 ? root.to : root.from
        shade: root.turning ? 0.45 * (1 - root.turn) : 0
    }
    Half {
        lower: true
        text: root.turning || root.turn <= 0 ? root.from : root.to
        shade: root.turning ? 0.35 * root.turn : 0
    }
    Half {
        visible: root.turning && root.tilt > 0
        text: root.from
        squash: Math.max(0.001, root.tilt)
        shade: 0.5 * (1 - root.tilt)
    }
    Half {
        lower: true
        visible: root.turning && root.tilt <= 0
        text: root.to
        squash: Math.max(0.001, -root.tilt)
        shade: 0.5 * (1 + root.tilt)
    }

    // The split, and the two pins it turns on.
    Rectangle { y: root.middle - 1.5; width: root.width; height: 3; color: "#0f0e0d" }
    Rectangle { x: -1; y: root.middle - 15; width: 9; height: 30; color: root.hinge }
    Rectangle { x: root.width - 8; y: root.middle - 15; width: 9; height: 30; color: root.hinge }
}
