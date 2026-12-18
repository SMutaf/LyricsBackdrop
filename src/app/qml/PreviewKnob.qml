import QtQuick

// One sizing handle in the preview: a small round knob on the middle of an
// edge, the way a drawing program marks a selected thing.
//
// It is grabbed only from the outside of the edge. The inside belongs to
// the thing itself, which is dragged to move it, so however small that
// thing is made, there is still somewhere on it to take hold of. When it is
// too small for a knob to sit on its edge without covering it, the knob
// steps out past the edge, where it is still easy to find.
Item {
    id: knob

    // Which edge: "left", "right", "top" or "bottom".
    property string side: "right"
    // The middle of that edge, in the parent's pixels.
    property real edgeX: 0
    property real edgeY: 0
    // How long the edge is, to know when to step out past it.
    property real edgeLength: 100
    // What positions are reported in.
    property Item frame: null

    signal grabbed(point at)
    signal dragged(point at)
    signal letGo()

    readonly property bool sideways: knob.side === "left" || knob.side === "right"
    readonly property int way: knob.side === "left" || knob.side === "top" ? -1 : 1
    readonly property bool held: hit.pressed
    readonly property bool hovered: hit.containsMouse

    // Out past the edge when the edge is too short to carry a knob.
    readonly property real out: knob.edgeLength < 56 ? 11 : 0

    // How deep the grip reaches out from the edge, and how far along it.
    readonly property real depth: 18 + knob.out
    readonly property real along: 30

    // The grip: all of it outside the edge but a sliver.
    x: knob.sideways ? (knob.way < 0 ? knob.edgeX - knob.depth : knob.edgeX - 3)
                     : knob.edgeX - knob.along / 2
    y: knob.sideways ? knob.edgeY - knob.along / 2
                     : (knob.way < 0 ? knob.edgeY - knob.depth : knob.edgeY - 3)
    width: knob.sideways ? knob.depth + 3 : knob.along
    height: knob.sideways ? knob.along : knob.depth + 3

    EditorPalette { id: ui }

    // The knob itself, on the edge or just past it.
    Rectangle {
        property real size: hit.pressed ? 12 : (hit.containsMouse ? 11 : 9)

        width: size
        height: size
        radius: size / 2
        x: (knob.sideways ? knob.edgeX + knob.way * knob.out : knob.edgeX) - knob.x - size / 2
        y: (knob.sideways ? knob.edgeY : knob.edgeY + knob.way * knob.out) - knob.y - size / 2

        color: hit.pressed ? ui.accent : "#ffffff"
        border.width: 1.5
        border.color: hit.pressed || hit.containsMouse ? ui.accent : "#5a5a5a"
        antialiasing: true

        Behavior on size {
            NumberAnimation { duration: 90; easing.type: Easing.OutCubic }
        }
    }

    MouseArea {
        id: hit

        anchors.fill: parent
        hoverEnabled: true
        preventStealing: true
        cursorShape: knob.sideways ? Qt.SizeHorCursor : Qt.SizeVerCursor

        onPressed: function(mouse) { knob.grabbed(mapToItem(knob.frame, mouse.x, mouse.y)); }
        onPositionChanged: function(mouse) {
            if (pressed) {
                knob.dragged(mapToItem(knob.frame, mouse.x, mouse.y));
            }
        }
        onReleased: knob.letGo()
        onCanceled: knob.letGo()
    }
}
