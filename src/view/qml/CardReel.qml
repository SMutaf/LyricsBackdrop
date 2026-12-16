import QtQuick

// One of a cassette's two reels as it is seen through the window: the pack
// of tape wound on it, brown and as large as the tape on it, and the white
// hub in its middle with its six teeth, turned by the card.
//
// Its own file, as all three tape cards show a pair.
Item {
    id: reel

    // The hub's side, the pack's (larger when more tape is on it), and how
    // far the hub has turned, in degrees.
    property real hub: 100
    property real pack: 140
    property real turn: 0

    property color tape: "#3c281e"
    property color plastic: "#ececec"

    width: Math.max(reel.hub, reel.pack)
    height: width

    Rectangle {
        anchors.centerIn: parent
        width: reel.pack
        height: width
        radius: width / 2
        color: reel.tape
        antialiasing: true
    }

    Item {
        anchors.centerIn: parent
        width: reel.hub
        height: width
        rotation: reel.turn

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: reel.plastic
            antialiasing: true
        }
        // The six windows between the spokes.
        Repeater {
            model: 6

            Item {
                required property int index

                anchors.fill: parent
                rotation: index * 60

                Rectangle {
                    x: parent.width / 2 - width / 2
                    y: parent.height * 0.1
                    width: parent.width * 0.2
                    height: parent.height * 0.26
                    radius: width / 2
                    color: reel.tape
                    opacity: 0.85
                    antialiasing: true
                }
            }
        }
        // The hole for the spindle, with its teeth.
        Rectangle {
            anchors.centerIn: parent
            width: parent.width * 0.34
            height: width
            radius: width / 2
            color: Qt.darker(reel.plastic, 1.35)
            antialiasing: true
        }
        Repeater {
            model: 3

            Rectangle {
                required property int index

                x: parent.width / 2 - width / 2
                y: parent.height / 2 - height / 2
                width: parent.width * 0.06
                height: parent.width * 0.3
                rotation: index * 60
                color: reel.plastic
                antialiasing: true
            }
        }
    }
}
