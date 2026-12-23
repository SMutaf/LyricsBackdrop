import QtQuick

// Something to press: with the mouse, or reached with Tab and pressed with
// the space bar or Enter.
//
// Every button, key, row and card in this window has one over it, so that
// all of them answer the keyboard and all of them have a name for a screen
// reader to say.
MouseArea {
    id: root

    // What it is called, for somebody who hears the window rather than sees
    // it.
    property string says: ""

    // One of several, and whether it is the one in use.
    property bool choice: false
    property bool current: false

    // The ring that shows where Tab has got to: how round, and how far
    // outside. Below nothing it is drawn inside, for what reaches the edges.
    property real corner: ui.radius
    property real clear: 3

    hoverEnabled: true
    cursorShape: Qt.PointingHandCursor
    activeFocusOnTab: true

    Accessible.role: root.choice ? Accessible.RadioButton : Accessible.Button
    Accessible.name: root.says
    Accessible.focusable: true
    Accessible.checkable: root.choice
    Accessible.checked: root.current
    Accessible.onPressAction: root.clicked(null)

    Keys.onSpacePressed: root.clicked(null)
    Keys.onReturnPressed: root.clicked(null)
    Keys.onEnterPressed: root.clicked(null)

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        anchors.margins: -root.clear
        radius: Math.max(0, root.corner + root.clear)
        color: "transparent"
        border.width: 2
        border.color: ui.text
        visible: root.activeFocus
    }
}
