import QtQuick

// The mark of whatever can follow each word as it is sung: a line of three words with one
// of them lit, and, while it is pointed at, what that means.
Rectangle {
    id: root

    objectName: "wordByWordMark"

    // Whether it says what it means.
    property bool open: false

    width: 41 + (root.open ? meaning.implicitWidth + 7 : 0)
    height: 18
    radius: 9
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
        opacity: root.open ? 1 : 0

        Behavior on opacity {
            NumberAnimation { duration: 160 }
        }
    }
}
