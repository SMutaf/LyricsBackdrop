import QtQuick
import QtQuick.Dialogs

// A colour: the swatch opens the system's colour picker, and the box beside
// it takes a value typed in, which is how somebody with a palette in front of
// them actually works.
Item {
    id: root

    property color value: "#ffffff"

    signal picked(color value)

    implicitHeight: 30

    EditorPalette { id: ui }

    function formatted(colour) {
        return colour.toString();
    }

    // Typing into the box breaks its binding to the value, so the value is
    // kept beside it and put back whenever it changes from elsewhere and the
    // box is not being used.
    readonly property string external: formatted(value)
    onExternalChanged: {
        if (!field.activeFocus) {
            field.text = external;
        }
    }

    Row {
        anchors.fill: parent
        spacing: 8

        Rectangle {
            width: 40
            height: parent.height
            radius: 6

            color: root.value
            border.width: 1
            border.color: ui.line

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: dialog.open()
            }
        }

        Rectangle {
            width: parent.width - 48
            height: parent.height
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

                text: root.external
                color: ui.text
                font.pixelSize: ui.fontSize
                selectByMouse: true
                selectionColor: ui.accentDim

                // Only hex gets as far as being read, so there is no such
                // thing here as a colour that cannot be made sense of.
                validator: RegularExpressionValidator {
                    regularExpression: /#?[0-9A-Fa-f]{6}([0-9A-Fa-f]{2})?/
                }

                onEditingFinished: {
                    if (!field.acceptableInput) {
                        field.text = root.external;
                        return;
                    }

                    const typed = Qt.color(field.text.charAt(0) === "#"
                                           ? field.text
                                           : "#" + field.text);
                    if (typed.toString() === root.external) {
                        field.text = root.external;
                        return;
                    }

                    root.picked(typed);
                }
            }
        }
    }

    ColorDialog {
        id: dialog

        selectedColor: root.value
        onAccepted: root.picked(dialog.selectedColor)
    }
}
