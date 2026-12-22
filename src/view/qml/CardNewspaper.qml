import QtQuick

// The front page of an evening paper on newsprint, and the line being sung is
// its headline.
//
// A masthead in blackletter where the system has one, today's date and the
// edition on a ruled strip under it, the headline over up to three rows and
// the singer in the byline. The cover is printed as newsprint prints a
// photograph, in one ink in dots on a turned grid, with its caption; in the
// column beside it are the line before this one and the line to come. The page
// has been folded once across the middle, the print of the other side shows
// through, and its edges are toothed where the press cut it.
CardPlate {
    id: look

    look: "newspaper"
    telling: true

    readonly property color ink: "#1b1813"
    readonly property string blackletter: Qt.fontFamilies().indexOf("Old English Text MT") >= 0
                                          ? "Old English Text MT" : "Playfair Display"

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 31
        base: "#eae4d3"
        clouds: 8
        grain: 8
        fibres: 60
        edge: 0.16
    }

    // The other side of the sheet.
    Item {
        anchors.fill: parent
        opacity: 0.05
        transform: Scale { origin.x: look.w / 2; xScale: -1 }

        readonly property string others: look.card !== null && look.card.song !== null
                                         ? look.card.song.lines.slice(0, 60).join(". ") : ""

        Repeater {
            model: 3

            Text {
                required property int index

                x: look.at(40 + index * 208)
                y: look.at(180)
                width: look.at(192)
                height: look.at(700)
                text: parent.others.slice(index * 420) + " " + parent.others
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                elide: Text.ElideRight
                clip: true
                color: "black"
                font.family: "Georgia"
                font.pixelSize: look.pt(15)
            }
        }
    }

    component Rule: Rectangle {
        property real down: 0
        property real thick: 1

        x: look.at(36)
        y: look.at(down)
        width: look.at(618)
        height: look.px(thick)
        color: look.ink
    }

    CardPrint {
        x: look.at(36)
        y: look.at(446)
        width: look.at(384)
        height: look.at(384)
        art: look.art
        colour: look.base
        unit: look.u
        fine: look.fine
        way: "dots"
        pitch: 3.6
        hard: 1.05
        middle: 0.3
        ink: look.ink
    }

    CardInk {
        anchors.fill: parent
        unit: look.u
        fine: look.fine

        Rule { down: 26; thick: 3 }
        CardType {
            u: look.u
            x: look.at(36)
            width: look.at(618)
            down: 32
            tall: 86
            size: look.blackletter === "Playfair Display" ? 58 : 70
            horizontalAlignment: Text.AlignHCenter
            text: "The Evening Chorus"
            color: look.ink
            font.family: look.blackletter
            font.weight: look.blackletter === "Playfair Display" ? Font.Black : Font.Normal
        }
        Rule { down: 120 }
        CardType {
            u: look.u
            x: look.at(36)
            width: look.at(420)
            down: 122
            tall: 30
            size: 16.5
            text: Qt.formatDate(look.now, "dddd, d MMMM yyyy")
            color: look.ink
            font.family: "Georgia"
        }
        CardType {
            u: look.u
            x: look.at(454)
            width: look.at(200)
            down: 122
            tall: 30
            size: 16.5
            horizontalAlignment: Text.AlignRight
            text: "Late edition"
            color: look.ink
            font.family: "Georgia"
        }
        Rule { down: 153; thick: 3 }

        CardType {
            u: look.u
            x: look.at(36)
            width: look.at(618)
            down: 383
            tall: 30
            size: 21
            horizontalAlignment: Text.AlignHCenter
            text: look.artist === "" ? "" : "By " + look.artist
            color: look.ink
            font.family: "Georgia"
            font.italic: true
        }
        Rule { down: 424 }

        Rectangle {
            x: look.at(36) - border.width
            y: look.at(446) - border.width
            width: look.at(384) + border.width * 2
            height: width
            color: "transparent"
            border.width: 1
            border.color: look.ink
        }
        CardType {
            u: look.u
            x: look.at(36)
            width: look.at(384)
            down: 840
            tall: 26
            size: 17
            text: look.title === "" ? "" : "The sleeve of “" + look.title + "”."
            color: look.ink
            font.family: "Georgia"
            font.italic: true
        }

        Rectangle {
            x: look.at(436)
            y: look.at(446)
            width: 1
            height: look.at(384)
            color: look.ink
        }

        CardLine {
            id: before

            card: look.card
            by: -1
            x: look.at(452)
            y: look.at(440)
            width: look.at(204)
            height: look.at(186)
            size: look.pt(31)
            smallest: 0.75
            wrapMode: Text.Wrap
            maximumLineCount: 5
            lineHeight: 1.04
            color: "#6d6455"
            font.family: "Georgia"
            font.letterSpacing: -0.01 * look.pt(31)
        }
        Rectangle {
            id: between

            x: look.at(452)
            y: before.y + Math.ceil(before.contentHeight) + look.at(20)
            width: look.at(204)
            height: 1
            color: look.ink
            opacity: before.words !== "" && after.words !== "" ? 1 : 0
        }
        CardLine {
            id: after

            card: look.card
            by: 1
            x: look.at(452)
            y: before.words !== "" ? between.y + look.at(18) : look.at(440)
            width: look.at(204)
            height: look.at(186)
            size: look.pt(31)
            smallest: 0.75
            wrapMode: Text.Wrap
            maximumLineCount: 5
            lineHeight: 1.04
            color: look.ink
            font.family: "Georgia"
            font.letterSpacing: -0.01 * look.pt(31)
        }
    }

    // The fold across the middle.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.1) }
            GradientStop { position: 0.3; color: Qt.rgba(1, 1, 1, 0) }
            GradientStop { position: 0.497; color: Qt.rgba(0.24, 0.16, 0.04, 0.05) }
            GradientStop { position: 0.5; color: Qt.rgba(0.24, 0.16, 0.04, 0.17) }
            GradientStop { position: 0.5025; color: Qt.rgba(1, 1, 1, 0.16) }
            GradientStop { position: 0.58; color: Qt.rgba(1, 1, 1, 0) }
            GradientStop { position: 1.0; color: Qt.rgba(0.24, 0.16, 0.04, 0.07) }
        }
    }
}
