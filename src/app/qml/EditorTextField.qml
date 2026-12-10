import QtQuick

// A line of text, for the properties that are one: the font family, and
// whatever else the schema grows that is a name rather than a number. Shown
// in a display, like the name strip above a channel.
Item {
    id: root

    property string value: ""
    property string placeholder: ""

    // What is in the box this moment, for a caller with a button beside it
    // rather than a value to put back.
    readonly property alias typed: field.text

    signal edited(string value)

    // Enter, which is not the same thing as leaving the box: a caller may
    // treat one as pressing the button beside it and the other as nothing.
    signal accepted(string value)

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
        radius: 4

        color: ui.lcd
        border.width: 1
        border.color: field.activeFocus ? ui.accent : "#000000"

        TextInput {
            id: field

            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter

            text: root.value
            color: ui.lcdText
            font.family: ui.lcdFont
            font.pixelSize: 13
            selectByMouse: true
            selectionColor: "#1f5a35"

            onEditingFinished: {
                if (field.text !== root.value) {
                    root.edited(field.text);
                }
            }

            onAccepted: root.accepted(field.text)
        }

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            visible: field.text === ""
            text: root.placeholder
            color: "#3f6b4d"
            font.family: ui.lcdFont
            font.pixelSize: 13
        }
    }
}
