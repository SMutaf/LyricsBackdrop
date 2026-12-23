import QtQuick
import QtQuick.Dialogs

// A colour: a row of round swatches for the few colours most people want,
// and at the end of it a swatch of one's own. That last one opens the exact
// way in -- the system's colour picker, and a box that takes a hex value --
// which is how somebody with a palette in front of them actually works.
//
// Like the other controls it keeps no colour of its own: it shows the value
// it is given and reports what was picked.
Item {
    id: root

    property color value: "#ffffff"

    // What it is the colour of, for a screen reader to say.
    property string says: ""

    signal picked(color value)

    // A swatch before the others that is whatever the cover of the song has, for the
    // places that can follow it: a small record, in the colour it comes to now.
    property bool offersAlbum: false
    property bool fromAlbum: false
    property color albumColour: "#808080"
    readonly property bool albumPointedAt: albumArea.containsMouse

    signal albumPicked()

    // Whether the picker is there from the start for a colour that is none of the
    // swatches. Not where there are several of these, one below the other.
    property bool opensOnOwn: true

    // Colours that read well over a wallpaper, light first.
    property var swatches: ["#ffffff", "#f5ecd7", "#ffd66b", "#f2a07b",
                            "#b9f0c9", "#8fb3ff", "#c9b6ff", "#111111"]

    // Whether the exact way in is open. Open from the start when the colour
    // is one of the user's own, so what they typed is there to be seen.
    property bool advanced: false
    Component.onCompleted: root.advanced = root.opensOnOwn && root.isOwn

    implicitHeight: swatchRow.height + (root.advanced ? exact.height + 10 : 0)

    EditorPalette { id: ui }

    function formatted(colour) {
        return colour.toString();
    }

    readonly property string external: formatted(value)
    readonly property bool isOwn: !root.fromAlbum && root.swatches.indexOf(root.external.toLowerCase()) < 0

    // Typing into the box breaks its binding to the value, so the value is
    // kept beside it and put back whenever it changes from elsewhere and the
    // box is not being used.
    onExternalChanged: {
        if (!field.activeFocus) {
            field.text = external;
        }
    }

    Row {
        id: swatchRow

        height: 30
        spacing: 4

        Item {
            objectName: "albumSwatch"
            width: 30
            height: 30
            visible: root.offersAlbum

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "transparent"
                border.width: 2
                border.color: ui.text
                visible: root.fromAlbum
            }

            Rectangle {
                anchors.centerIn: parent
                width: 20
                height: 20
                radius: 10
                color: root.albumColour
                border.width: 1
                border.color: ui.line
                scale: albumArea.containsMouse && !root.fromAlbum ? 1.12 : 1.0

                Behavior on scale {
                    NumberAnimation { duration: 90 }
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 8
                    height: 8
                    radius: 4
                    color: "#f5f4ef"

                    Rectangle {
                        anchors.centerIn: parent
                        width: 2
                        height: 2
                        radius: 1
                        color: "#1b1a19"
                    }
                }
            }

            EditorPress {
                id: albumArea

                anchors.fill: parent
                says: root.says + " " + qsTr("from the album")
                choice: true
                current: root.fromAlbum
                corner: 15
                clear: 1
                onClicked: root.albumPicked()
            }
        }

        Repeater {
            model: root.swatches

            delegate: Item {
                id: swatch

                required property string modelData

                readonly property bool current: !root.fromAlbum && root.external.toLowerCase() === swatch.modelData

                width: 30
                height: 30

                // The ring round the chosen one, with a gap between it and
                // the colour so a white swatch is still plainly ringed.
                Rectangle {
                    anchors.fill: parent
                    radius: width / 2
                    color: "transparent"
                    border.width: 2
                    border.color: ui.text
                    visible: swatch.current
                }

                Rectangle {
                    anchors.centerIn: parent
                    width: 20
                    height: 20
                    radius: 10

                    color: swatch.modelData
                    border.width: 1
                    border.color: ui.line
                    scale: area.containsMouse && !swatch.current ? 1.12 : 1.0

                    Behavior on scale {
                        NumberAnimation { duration: 90 }
                    }
                }

                EditorPress {
                    id: area

                    anchors.fill: parent
                    says: root.says + " " + swatch.modelData
                    choice: true
                    current: swatch.current
                    corner: 15
                    clear: 1
                    onClicked: root.picked(Qt.color(swatch.modelData))
                }
            }
        }

        // One's own: the colour itself when it is not one of the above, and
        // a little colour wheel when it is. It opens and closes the exact way
        // in under the row.
        Item {
            id: own

            width: 30
            height: 30

            Rectangle {
                anchors.fill: parent
                radius: width / 2
                color: "transparent"
                border.width: 2
                border.color: ui.text
                visible: root.isOwn || root.advanced
                opacity: root.isOwn ? 1.0 : 0.4
            }

            Canvas {
                id: wheel

                anchors.centerIn: parent
                width: 20
                height: 20
                visible: !root.isOwn

                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    const hues = ["#ff5a5a", "#ffd66b", "#7be08a", "#5ad1ff", "#8f7bff", "#ff6bd6"];
                    for (let i = 0; i < hues.length; ++i) {
                        ctx.beginPath();
                        ctx.moveTo(10, 10);
                        ctx.arc(10, 10, 10, i * Math.PI / 3 - Math.PI / 2, (i + 1) * Math.PI / 3 - Math.PI / 2);
                        ctx.closePath();
                        ctx.fillStyle = hues[i];
                        ctx.fill();
                    }
                }
            }

            Rectangle {
                anchors.centerIn: parent
                width: 20
                height: 20
                radius: 10
                visible: root.isOwn

                color: root.value
                border.width: 1
                border.color: ui.line
            }

            EditorPress {
                anchors.fill: parent
                says: root.says + " " + qsTr("of your own")
                corner: 15
                clear: 1
                onClicked: root.advanced = !root.advanced
            }
        }
    }

    // The exact way in: the system's picker behind the square, and the hex.
    Row {
        id: exact

        anchors.top: swatchRow.bottom
        anchors.topMargin: 10
        width: parent.width
        height: 30
        spacing: 8

        visible: root.advanced

        Rectangle {
            width: 40
            height: parent.height
            radius: ui.radius

            color: root.value
            border.width: 1
            border.color: ui.line

            EditorPress {
                anchors.fill: parent
                says: root.says + " " + qsTr("in the colour picker")
                onClicked: dialog.open()
            }
        }

        Rectangle {
            width: parent.width - 48
            height: parent.height
            radius: ui.radius

            color: ui.field
            border.width: 1
            border.color: field.activeFocus ? ui.accent : ui.line

            TextInput {
                id: field

                activeFocusOnTab: true
                Accessible.role: Accessible.EditableText
                Accessible.name: root.says

                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                verticalAlignment: TextInput.AlignVCenter

                text: root.external
                color: ui.text
                font.family: ui.monoFont
                font.pixelSize: 12
                selectByMouse: true
                selectionColor: ui.accentDim
                selectedTextColor: ui.text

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
