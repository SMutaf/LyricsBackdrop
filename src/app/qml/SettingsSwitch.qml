import QtQuick

// A setting that is on or off: what it is on the left, the switch on the
// right, and a line underneath when it needs explaining.
Item {
    id: root

    property string label: ""
    property string note: ""
    property bool checked: false

    signal toggled(bool checked)

    implicitHeight: column.implicitHeight

    // Dimmed rather than hidden when it cannot be used: a setting this
    // desktop does not support is still worth knowing about.
    opacity: enabled ? 1.0 : 0.4

    EditorPalette { id: ui }

    Column {
        id: column

        width: parent.width
        spacing: 4

        Item {
            width: parent.width
            height: 26

            Text {
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(0, parent.width - 46)

                text: root.label
                elide: Text.ElideRight
                color: ui.text
                font.pixelSize: ui.fontSize
            }

            EditorToggle {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter

                says: root.label
                checked: root.checked
                onToggled: function(state) { root.toggled(state); }
            }
        }

        SettingsNote {
            width: parent.width
            visible: root.note !== ""
            text: root.note
            font.pixelSize: ui.smallFontSize
        }
    }
}
