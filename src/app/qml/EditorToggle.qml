import QtQuick

// An on and off switch: a pill with a knob that crosses it. Like the slider,
// it reports and waits rather than keeping a state of its own.
Item {
    id: root

    property bool checked: false

    // What it turns on, for a screen reader to say.
    property string says: ""

    signal toggled(bool checked)

    implicitWidth: 34
    implicitHeight: 24

    EditorPalette { id: ui }

    Rectangle {
        id: track

        width: 34
        height: 20
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        radius: height / 2

        color: root.checked ? ui.accent : "transparent"
        border.width: root.checked ? 0 : 1
        border.color: area.containsMouse ? ui.textDim : ui.track

        Rectangle {
            width: 14
            height: 14
            radius: 7
            anchors.verticalCenter: parent.verticalCenter
            x: root.checked ? parent.width - width - 3 : 3

            color: root.checked ? ui.inkOnAccent : ui.track

            Behavior on x {
                NumberAnimation { duration: 120; easing.type: Easing.OutCubic }
            }
        }

        EditorPress {
            id: area

            anchors.fill: parent
            says: root.says
            corner: track.radius
            Accessible.role: Accessible.CheckBox
            Accessible.checkable: true
            Accessible.checked: root.checked
            onClicked: root.toggled(!root.checked)
        }
    }
}
