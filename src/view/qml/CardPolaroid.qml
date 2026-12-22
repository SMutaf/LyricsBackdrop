import QtQuick

// An instant photograph: the cover in a white frame with a deep foot, the
// words written into the foot by hand as they are sung, and the song's name
// small along its edge.
//
// The picture sits a hair below the frame, as it does under the film, so the
// frame throws a little shade on it; and it is glossy, with the light of the
// room lying across one corner.
CardPlate {
    id: look

    look: "polaroid"

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 5
        base: "#f8f6f0"
        clouds: 3
        grain: 3.2
    }

    // The film's own edge, pressed into the frame.
    Rectangle {
        x: look.at(34)
        y: look.at(35)
        width: look.at(572)
        height: look.at(574)
        radius: look.px(5)
        color: "transparent"
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0.32, 0.27, 0.2, 0.24) }
            GradientStop { position: 0.5; color: Qt.rgba(0.32, 0.27, 0.2, 0.08) }
            GradientStop { position: 1.0; color: "#ffffff" }
        }
    }

    Item {
        id: photo

        x: look.at(36)
        y: look.at(38)
        width: look.at(568)
        height: look.at(568)

        CardCover {
            anchors.fill: parent
            art: look.art
            colour: look.base
        }

        // Darker towards its corners, as such a lens leaves it, and a little
        // warm from the top.
        CardSheen {
            anchors.fill: parent
            outwards: true
            middle: Qt.point(0.5, 0.46)
            reach: Qt.size(0.72, 0.72)
            stops: Qt.vector4d(0, 0.62, 1.05, 1.05)
            c0: Qt.rgba(1, 0.94, 0.82, 0.02)
            c1: Qt.rgba(1, 0.94, 0.82, 0)
            c2: Qt.rgba(0.11, 0.04, 0.16, 0.26)
        }
        CardSheen {
            anchors.fill: parent
            degrees: 160
            stops: Qt.vector4d(0, 0.4, 1, 1)
            c0: Qt.rgba(1, 0.93, 0.77, 0.16)
            c1: Qt.rgba(1, 0.93, 0.77, 0)
        }
        // The gloss.
        CardSheen {
            anchors.fill: parent
            degrees: 118
            stops: Qt.vector4d(0, 0.24, 0.244, 1)
            c0: Qt.rgba(1, 1, 1, 0.2)
            c1: Qt.rgba(1, 1, 1, 0.09)
            c2: Qt.rgba(1, 1, 1, 0)
            c3: Qt.rgba(1, 1, 1, 0)
        }
        CardEdge {
            anchors.fill: parent
            radius: look.px(3)
            blur: Math.max(1.5, 4 * look.u)
            down: 2 * look.u
            tone: Qt.rgba(0.08, 0.03, 0.12, 0.6)
        }
    }

    CardType {
        u: look.u
        x: look.at(40)
        width: look.at(560)
        down: 814
        tall: 32
        size: 21
        horizontalAlignment: Text.AlignHCenter
        text: look.both
        color: "#716e74"
        font.family: "Ink Free"
        font.weight: Font.Bold
    }

    // The light on the frame's edges.
    Rectangle {
        width: look.w
        height: 1
        color: "white"
    }
    Rectangle {
        y: look.h - height
        width: look.w
        height: look.px(1.5)
        color: Qt.rgba(0.27, 0.23, 0.16, 0.22)
    }
}
