import QtQuick

// A lyric style, as a card. The themes' card, under its own name: the two are
// the same thing, a live view of what choosing it would do.
//
// A style that can follow each word as it is sung is marked for it, in the
// corner the other tags leave free: a line of three words with one of them
// lit, and, with the mouse on the card, what that means.
EditorThemeCard {
    id: root

    objectName: "lyricStyleCard"

    property bool followsWords: false

    says: root.followsWords ? qsTr("%1, word by word").arg(root.name) : root.name

    marks: Rectangle {
        objectName: "wordByWordMark"

        x: 7
        y: 7
        width: 41 + (root.hovered ? meaning.implicitWidth + 7 : 0)
        height: 18
        radius: 9
        visible: root.followsWords
        clip: true
        color: "#c0262522"
        border.width: 1
        border.color: "#4dffffff"

        Behavior on width {
            NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
        }

        Row {
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Repeater {
                // How wide each of the three words is.
                model: [6, 10, 5]

                Rectangle {
                    required property int index
                    required property int modelData

                    anchors.verticalCenter: parent.verticalCenter
                    width: modelData
                    height: 4
                    radius: 1.5
                    color: index === 1 ? "#ffffff" : "#73ffffff"
                }
            }
        }

        Text {
            id: meaning

            x: 38
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Word by word")
            color: "#ffffff"
            font.pixelSize: 10
            opacity: root.hovered ? 1 : 0

            Behavior on opacity {
                NumberAnimation { duration: 160 }
            }
        }
    }
}
