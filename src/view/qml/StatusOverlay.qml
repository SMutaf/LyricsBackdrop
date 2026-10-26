import QtQuick

// What the application has to say about the lyrics on screen.
//
// Two different things, kept apart because they behave differently: a message
// about something that just happened, which appears and goes, and tags
// describing the lyrics currently shown, which stay for as long as those
// lyrics do. The notification service decides which is which; this only draws
// them.
Item {
    id: root

    required property var lyrics
    required property var theme
    required property bool animationsEnabled

    readonly property int alignment: theme.horizontalAlignment === "left"
                                     ? Qt.AlignLeft
                                     : (theme.horizontalAlignment === "right"
                                        ? Qt.AlignRight : Qt.AlignHCenter)

    implicitHeight: tagRow.height + (message.visible ? message.height + spacing : 0)
    height: implicitHeight

    readonly property int spacing: 6

    Row {
        id: tagRow

        spacing: 8
        height: childrenRect.height

        x: {
            if (root.alignment === Qt.AlignLeft) {
                return 0;
            }
            if (root.alignment === Qt.AlignRight) {
                return root.width - width;
            }
            return (root.width - width) / 2;
        }

        Repeater {
            model: root.lyrics.statusTags

            delegate: Rectangle {
                id: tag

                required property string modelData

                width: tagLabel.implicitWidth + 16
                height: tagLabel.implicitHeight + 8
                radius: height / 2

                color: root.theme.scrimColor
                opacity: 0.55

                Text {
                    id: tagLabel

                    anchors.centerIn: parent

                    text: tag.modelData
                    color: root.theme.statusColor

                    font.family: root.theme.fontFamily === ""
                                 ? Qt.application.font.family
                                 : root.theme.fontFamily
                    font.pixelSize: Math.max(10, Math.round(root.theme.fontSizePx * 0.4))
                }
            }
        }
    }

    Text {
        id: message

        width: parent.width
        y: tagRow.height + (tagRow.height > 0 ? root.spacing : 0)

        text: root.lyrics.statusMessage
        color: root.theme.statusColor

        // Faded rather than hidden, so a message that has just been withdrawn
        // goes quietly instead of blinking out.
        opacity: text === "" ? 0.0 : 0.85
        visible: opacity > 0

        font.family: root.theme.fontFamily === ""
                     ? Qt.application.font.family
                     : root.theme.fontFamily
        font.pixelSize: Math.max(11, Math.round(root.theme.fontSizePx * 0.45))

        horizontalAlignment: root.alignment === Qt.AlignLeft
                             ? Text.AlignLeft
                             : (root.alignment === Qt.AlignRight
                                ? Text.AlignRight : Text.AlignHCenter)
        wrapMode: Text.WordWrap

        Behavior on opacity {
            enabled: root.animationsEnabled && root.theme.fadeDurationMs > 0
            NumberAnimation {
                duration: root.theme.fadeDurationMs
                easing.type: Easing.OutCubic
            }
        }
    }
}
