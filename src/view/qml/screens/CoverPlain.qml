import QtQuick

// No cover: a plain sleeve with the record's label showing.
Rectangle {
    id: root

    required property var tones

    color: root.tones.mid

    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height) * 0.5
        height: width
        radius: width / 2
        color: root.tones.hot

        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.09
            height: width
            radius: width / 2
            color: root.tones.mid
        }
    }
}
