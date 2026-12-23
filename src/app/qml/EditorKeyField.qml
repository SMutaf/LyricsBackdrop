import QtQuick

// A key to be chosen by pressing it.
Item {
    id: root

    // The key in use, by its name, or nothing.
    property string value: ""
    readonly property alias choosing: field.activeFocus

    // Turned down: a letter alone, which would be taken from all that is typed.
    property bool refused: false

    signal chosen(string value)

    implicitHeight: 34

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: ui.radius
        color: ui.lcd
        border.width: field.activeFocus ? 2 : 1
        border.color: field.activeFocus ? ui.accent : (area.containsMouse ? ui.textDim : ui.line)

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: field.activeFocus ? qsTr("Press a key") : (root.value === "" ? qsTr("None") : root.value)
            color: field.activeFocus || root.value === "" ? ui.textDim : ui.text
            font.pixelSize: 13
            font.weight: field.activeFocus || root.value === "" ? Font.Normal : Font.DemiBold
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            text: field.activeFocus ? qsTr("Backspace for none") : qsTr("Change")
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }
    }

    Item {
        id: field

        objectName: "keyField"
        onActiveFocusChanged: root.refused = false

        // Before the window's own shortcuts get to it.
        Keys.onShortcutOverride: function(event) { event.accepted = true; }

        Keys.onPressed: function(event) {
            event.accepted = true;
            if (event.key === Qt.Key_Escape) {
                field.focus = false;
                return;
            }
            if (event.key === Qt.Key_Backspace || event.key === Qt.Key_Delete && event.modifiers === Qt.NoModifier) {
                root.chosen("");
                field.focus = false;
                return;
            }
            if ([Qt.Key_Control, Qt.Key_Shift, Qt.Key_Alt, Qt.Key_Meta, Qt.Key_AltGr].indexOf(event.key) >= 0) {
                // The start of one.
                return;
            }
            const name = screenShow.keyFor(event.key, event.modifiers);
            root.refused = name === "";
            if (name !== "") {
                root.chosen(name);
                field.focus = false;
            }
        }
    }

    EditorPress {
        id: area

        anchors.fill: parent
        says: root.value === "" ? qsTr("Key, none") : qsTr("Key, %1").arg(root.value)
        onClicked: field.activeFocus ? field.focus = false : field.forceActiveFocus()
    }
}
