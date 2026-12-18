import QtQuick
import QtQuick.Controls.Basic

// A slim bar down the side of a list, for those who would rather drag than
// turn a wheel. Shown only when there is more than fits, faint until it is
// pointed at, and wider while it is held so it is easy to keep hold of.
ScrollBar {
    id: bar

    EditorPalette { id: ui }

    policy: bar.size < 1.0 ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
    minimumSize: 0.08
    padding: 2

    readonly property bool engaged: bar.hovered || bar.pressed

    contentItem: Rectangle {
        implicitWidth: bar.engaged ? 8 : 5
        implicitHeight: bar.engaged ? 8 : 5
        radius: width / 2

        color: ui.track
        opacity: bar.pressed ? 0.9 : (bar.hovered ? 0.7 : (bar.active ? 0.5 : 0.0))

        Behavior on opacity {
            NumberAnimation { duration: 160 }
        }
        Behavior on implicitWidth {
            NumberAnimation { duration: 120 }
        }
    }

    background: Item {}
}
