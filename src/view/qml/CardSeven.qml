import QtQuick

// Seven-inch single: a 45 slid half out of its paper sleeve, straight onto
// the wallpaper with no card round it. The sleeve plain kraft with a hole
// through which the label shows, the record's label in the cover's colour
// with the band and the song printed on it, a plastic centre in the big
// hole, and the record turning while the song plays. The line being sung
// sits under them both.
//
// Drawn on a frame of 780 by 600 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 780

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#e2402b"
    readonly property color label: look.base.hslSaturation < 0.1 ? "#e2402b"
                                   : Qt.hsla(look.base.hslHue, Math.max(0.55, look.base.hslSaturation),
                                             Math.max(0.38, Math.min(0.52, look.base.hslLightness)), 1)

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    property real turn: 0
    FrameAnimation {
        running: look.playing
        // Forty-five turns a minute.
        onTriggered: look.turn = (look.turn + Math.min(0.1, Math.max(0, frameTime)) * 270) % 360
    }

    // A soft shadow under each, as they lie on the desktop.
    component Shade: Rectangle {
        color: Qt.rgba(0, 0, 0, 0.28)
    }

    Shade {
        x: look.px(18)
        y: look.px(26)
        width: look.px(400)
        height: width
        radius: look.px(4)
    }

    // The sleeve.
    Rectangle {
        id: sleeve

        x: look.px(10)
        y: look.px(14)
        width: look.px(400)
        height: width
        radius: look.px(3)
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#e2d6bb" }
            GradientStop { position: 1.0; color: "#d2c4a4" }
        }

        Text {
            x: look.px(22)
            y: parent.height - look.px(48)
            text: "45 RPM  ·  SIDE A"
            color: "#6d5d3f"
            font.family: "Oswald"
            font.weight: Font.Bold
            font.letterSpacing: look.px(3)
            font.pixelSize: Math.round(look.px(22))
        }
    }

    // The record.
    Shade {
        x: look.px(392)
        y: look.px(22)
        width: look.px(380)
        height: width
        radius: width / 2
    }

    Item {
        id: disc

        x: look.px(380)
        y: look.px(14)
        width: look.px(380)
        height: width
        rotation: look.turn

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "#151515"
        }

        // Grooves.
        Repeater {
            model: 18
            Rectangle {
                required property int index
                anchors.centerIn: parent
                width: disc.width * (0.96 - index * 0.032)
                height: width
                radius: width / 2
                color: "transparent"
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, index % 3 === 0 ? 0.07 : 0.035)
            }
        }

        // The label.
        Rectangle {
            anchors.centerIn: parent
            width: disc.width * 0.42
            height: width
            radius: width / 2
            color: look.label

            Text {
                y: parent.height * 0.12
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: look.card !== null ? look.card.artist.toLocaleUpperCase() : ""
                color: "#ffffff"
                elide: Text.ElideRight
                leftPadding: parent.width * 0.16
                rightPadding: parent.width * 0.16
                font.family: "Oswald"
                font.weight: Font.Bold
                font.pixelSize: Math.round(look.px(17))
            }
            Text {
                y: parent.height * 0.68
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: look.card !== null ? look.card.title : ""
                color: "#ffffff"
                elide: Text.ElideRight
                leftPadding: parent.width * 0.14
                rightPadding: parent.width * 0.14
                font.pixelSize: Math.round(look.px(16))
            }
        }

        // The plastic centre for the big hole.
        Rectangle {
            anchors.centerIn: parent
            width: look.px(54)
            height: width
            radius: width / 2
            color: "#ffd23f"
            border.width: look.px(4)
            border.color: "#c9a21a"

            Rectangle {
                anchors.centerIn: parent
                width: look.px(10)
                height: width
                radius: width / 2
                color: "#151515"
            }
        }
    }

    // A glint across the record that stays still while it turns.
    Rectangle {
        x: disc.x
        y: disc.y
        width: disc.width
        height: disc.height
        radius: width / 2
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.2; color: Qt.rgba(1, 1, 1, 0) }
            GradientStop { position: 0.45; color: Qt.rgba(1, 1, 1, 0.06) }
            GradientStop { position: 0.6; color: Qt.rgba(1, 1, 1, 0) }
        }
    }
}
