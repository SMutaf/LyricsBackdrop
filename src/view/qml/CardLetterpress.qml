import QtQuick

// A show poster hand-set in wood and metal type and pressed on cream stock:
// the singer in a red bar across its head, the song between two stars, and the
// line being sung between double rules, in fat type whose every row is as wide
// as the forme. The next line waits under it in red.
//
// The type was pressed in, and it shows: there is a light edge under each
// letter, a dark one over it, and a speck missing where the wood was worn.
CardPlate {
    id: look

    look: "letterpress"

    readonly property color navy: "#1b2a47"
    readonly property color red: "#c9382e"

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 61
        base: "#f1e8d3"
        clouds: 6
        grain: 6
        fibres: 80
    }

    component Rule: Rectangle {
        property real down: 0
        property real thick: 2

        x: look.at(40)
        y: look.at(down)
        width: look.at(580)
        height: look.px(thick)
        color: look.navy
    }

    CardInk {
        anchors.fill: parent
        unit: look.u
        fine: look.fine
        press: 1

        Rectangle {
            x: look.at(40)
            y: look.at(40)
            width: look.at(580)
            height: look.at(92)
            color: look.red
        }
        CardType {
            u: look.u
            x: look.at(56)
            width: look.at(548)
            down: 40
            tall: 92
            size: 44
            spaced: 0.01
            smallest: 0.45
            horizontalAlignment: Text.AlignHCenter
            text: look.capitals(look.artist === "" ? look.title : look.artist)
            color: "#f3ead5"
            font.family: "Bungee"
        }

        Row {
            id: named

            readonly property real most: look.at(580)

            anchors.horizontalCenter: parent.horizontalCenter
            y: look.at(148)
            height: look.at(60)
            spacing: look.px(16)
            visible: look.title !== "" && look.artist !== ""

            component Star: Text {
                height: named.height
                verticalAlignment: Text.AlignVCenter
                text: "★"
                color: look.red
                font.family: "Segoe UI Symbol"
                font.pixelSize: look.pt(25)
            }

            Star {}
            Text {
                height: named.height
                width: Math.min(implicitWidth, named.most - look.at(100))
                verticalAlignment: Text.AlignVCenter
                text: look.capitals(look.title)
                textFormat: Text.PlainText
                elide: Text.ElideRight
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: look.pt(20)
                color: look.red
                font.family: "Oswald"
                font.weight: Font.DemiBold
                font.pixelSize: look.pt(32)
                font.letterSpacing: 0.09 * look.pt(32)
            }
            Star {}
        }

        Rule { down: 216; thick: 7 }
        Rule { down: 227 }

        Rule { down: 740 }
        Rule { down: 746; thick: 7 }
        CardLine {
            card: look.card
            x: look.at(40)
            y: look.at(762)
            width: look.at(580)
            height: look.at(78)
            size: look.pt(38)
            smallest: 0.6
            wrapMode: Text.Wrap
            maximumLineCount: 2
            lineHeight: 0.82
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: look.red
            font.family: "Playfair Display"
            font.weight: Font.Bold
        }
        Rule { down: 850 }
    }
}
