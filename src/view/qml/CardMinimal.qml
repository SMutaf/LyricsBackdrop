import QtQuick

// Swiss and plain: heavy type on white inside a black frame, ragged on the
// right, and a rule under it with the cover, the song and its singer.
//
// The one thing on it that is not black is a small square on the frame: it
// starts at the top left corner, goes once round, and is back there when the
// song ends.
CardPlate {
    id: look

    look: "minimal"

    readonly property color red: look.inked(0.55, 0.56, "#d8465a")

    Rectangle {
        anchors.fill: parent
        color: "#fbfaf7"
    }

    Rectangle {
        x: look.at(32)
        y: look.at(32)
        width: look.w - x * 2
        height: look.h - y * 2
        color: "transparent"
        border.width: look.px(8)
        border.color: "#101010"
    }

    // Round the frame, the way a clock goes.
    Rectangle {
        readonly property real across: look.sheet[0] - 72
        readonly property real down: look.sheet[1] - 72
        readonly property real gone: look.progress * 2 * (across + down)
        readonly property point where: gone < across ? Qt.point(gone, 0)
                                       : gone < across + down ? Qt.point(across, gone - across)
                                       : gone < 2 * across + down ? Qt.point(2 * across + down - gone, down)
                                       : Qt.point(0, Math.max(0, 2 * (across + down) - gone))

        x: (36 + where.x) * look.u - width / 2
        y: (36 + where.y) * look.u - height / 2
        width: look.px(40)
        height: width
        antialiasing: true
        color: "#fbfaf7"

        Rectangle {
            anchors.centerIn: parent
            width: look.px(26)
            height: width
            antialiasing: true
            color: look.red
        }
    }

    Rectangle {
        x: look.at(78)
        y: look.at(716)
        width: look.at(524)
        height: look.px(4)
        color: "#101010"
    }
    CardCover {
        x: look.at(78)
        y: look.at(744)
        width: look.at(84)
        height: width
        art: look.art
        colour: look.base
    }
    CardType {
        u: look.u
        x: look.at(184)
        width: look.at(400)
        down: 749
        tall: 38
        size: 28
        spaced: -0.015
        text: look.title
        color: "#101010"
        font.family: "Segoe UI"
        font.weight: Font.Bold
    }
    CardType {
        u: look.u
        x: look.at(184)
        width: look.at(400)
        down: 789
        tall: 30
        size: 21
        text: look.artist
        color: "#5d5b57"
        font.family: "Segoe UI"
    }
}
