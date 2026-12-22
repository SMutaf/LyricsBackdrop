import QtQuick

// A concert poster of the Swiss school: one big circle in the cover's colour
// printed over the cover in black and white, so that where they cross the red
// takes the picture's light and dark, and everything else hung on its grid in
// one plain face. The song and its singer stand at the top left, today's date
// and the time at the top right, and the line is the block of type at the
// foot.
CardPlate {
    id: look

    look: "swiss"
    telling: true

    readonly property color paper: "#eee9df"
    readonly property color red: look.card !== null && look.card.colourMode === "custom"
                                 ? look.base : look.inked(0.62, 0.505, "#d23245")

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 71
        base: look.paper
        clouds: 3
        grain: 5
    }

    Rectangle {
        x: look.at(-120)
        y: look.at(140)
        width: look.at(500)
        height: width
        radius: width / 2
        antialiasing: true
        color: look.red
    }

    // Black over red is black and paper over red is red: what two inks do on
    // one sheet, the picture's black laid over what is there.
    CardPrint {
        x: look.at(270)
        y: look.at(250)
        width: look.at(350)
        height: width
        art: look.art
        colour: look.base
        unit: look.u
        fine: look.fine
        hard: 1.32
        middle: 0.46
        grain: 16
        ink: "#111111"
    }

    component Head: CardType {
        u: look.u
        tall: 32
        size: 27
        spaced: -0.02
        color: "#111111"
        font.family: "Segoe UI"
    }
    Head {
        x: look.at(40)
        width: look.at(460)
        down: 33
        text: look.artist
        font.weight: Font.ExtraBold
    }
    Head {
        x: look.at(40)
        width: look.at(460)
        down: 64
        text: look.title
    }
    Head {
        x: look.at(500)
        width: look.at(120)
        down: 33
        horizontalAlignment: Text.AlignRight
        text: Qt.formatDate(look.now, "dd.MM")
    }
    Head {
        x: look.at(500)
        width: look.at(120)
        down: 64
        horizontalAlignment: Text.AlignRight
        text: Qt.formatTime(look.now, "HH:mm")
    }
}
