import QtQuick

// A pair of level meters, the stack of lamps a desk shows its output on:
// green, then amber, then red at the top. Fed from the placeholder song's
// rhythm, so they move with the preview.
Item {
    id: root

    property real levelLeft: 0
    property real levelRight: 0

    // How many lamps in each.
    property int segments: 14

    implicitWidth: segments * 6
    implicitHeight: 14

    EditorPalette { id: ui }

    Column {
        anchors.fill: parent
        spacing: 2

        Repeater {
            model: [root.levelLeft, root.levelRight]

            delegate: Row {
                id: meter

                required property real modelData

                spacing: 2

                Repeater {
                    model: root.segments

                    delegate: Rectangle {
                        required property int index

                        readonly property real at: (index + 1) / root.segments
                        readonly property bool lit: meter.modelData >= at - 0.5 / root.segments

                        width: 4
                        height: 6
                        radius: 1

                        color: {
                            const hue = at > 0.86 ? ui.ledRed : (at > 0.64 ? ui.accent : ui.ledGreen);
                            return lit ? hue : ui.ledOff;
                        }
                    }
                }
            }
        }
    }
}
