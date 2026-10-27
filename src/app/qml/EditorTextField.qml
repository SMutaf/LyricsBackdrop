import QtQuick

// A line of text, for the properties that are one: the font family, and
// whatever else the schema grows that is a name rather than a number.
Item {
    id: root

    property string value: ""
    property string placeholder: ""

    signal edited(string value)

    implicitHeight: 30

    EditorPalette { id: ui }

    // Typing breaks the binding to the value, so the value is kept beside the
    // box and put back whenever it changes from elsewhere, such as an undo.
    onValueChanged: {
        if (!field.activeFocus) {
            field.text = value;
        }
    }

    Rectangle {
        anchors.fill: parent
        radius: 6

        color: ui.panel
        border.width: 1
        border.color: field.activeFocus ? ui.accent : ui.line

        TextInput {
            id: field

            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter

            text: root.value
            color: ui.text
            font.pixelSize: ui.fontSize
            selectByMouse: true
            selectionColor: ui.accentDim

            onEditingFinished: {
                if (field.text !== root.value) {
                    root.edited(field.text);
                }
            }
        }

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            visible: field.text === ""
            text: root.placeholder
            color: ui.textDim
            font.pixelSize: ui.fontSize
        }
    }
}
