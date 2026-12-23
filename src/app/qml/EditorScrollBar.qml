import QtQuick
import QtQuick.Controls.Basic

// A slim bar down the side of a list, for those who would rather drag than
// turn a wheel. There whenever there is more than fits, since a bar that
// hides until the list moves tells nobody that it can; stronger while it is
// pointed at, and wider while it is held.
ScrollBar {
    id: bar

    objectName: "scrollBar"

    EditorPalette { id: ui }

    policy: bar.size < 1.0 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    minimumSize: 0.08
    padding: 2

    readonly property bool engaged: bar.hovered || bar.pressed

    // As wide to take hold of as a finger-thin bar can be, with only the
    // edge of it drawn.
    contentItem: Item {
        implicitWidth: 10
        implicitHeight: 10

        Rectangle {
            anchors.right: parent.right
            width: bar.engaged ? 8 : 5
            height: parent.height
            radius: width / 2

            color: ui.track
            opacity: bar.pressed ? 1.0 : (bar.hovered ? 0.85 : (bar.active ? 0.7 : 0.5))

            Behavior on opacity {
                NumberAnimation { duration: 160 }
            }
            Behavior on width {
                NumberAnimation { duration: 120 }
            }
        }
    }

    background: Item {}
}
