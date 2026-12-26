import QtQuick

import lw.view

// The album cover, small and with round corners, on something of one colour:
// its corners are covered with that colour rather than cut, which costs a
// rectangle instead of a pass over the picture.
Item {
    id: root

    property url source: ""
    property real corner: 12
    property color ground: "black"
    property color accent: "white"

    // Decoded no larger than it is seen.
    property real unit: 1

    Rectangle {
        anchors.fill: parent
        color: root.accent
        visible: picture.status !== Image.Ready

        // A note, for a song with no cover: its head, its stem and its flag.
        Rectangle {
            x: parent.width * 0.3
            y: parent.height * 0.58
            width: parent.width * 0.24
            height: width * 0.8
            radius: height / 2
            rotation: -18
            color: "white"
        }
        Rectangle {
            x: parent.width * 0.49
            y: parent.height * 0.24
            width: parent.width * 0.055
            height: parent.height * 0.42
            color: "white"
        }
        Rectangle {
            x: parent.width * 0.49
            y: parent.height * 0.24
            width: parent.width * 0.22
            height: parent.height * 0.1
            radius: height / 3
            color: "white"
        }
    }

    Image {
        id: picture

        anchors.fill: parent
        source: root.source
        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        mipmap: true

        readonly property int finely: Math.max(16, Math.ceil(root.width * root.unit * Pixels.ratio * 1.5))
        sourceSize: Qt.size(finely, finely)
    }

    Rectangle {
        readonly property real rim: root.corner * 0.42 + 1

        anchors.fill: parent
        anchors.margins: -rim
        radius: root.corner + rim
        color: "transparent"
        border.width: rim + 0.5
        border.color: root.ground
    }
}
