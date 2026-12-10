import QtQuick

import "card_specs.js" as Specs

// Ticket: cream card stock with a band of the cover's colour along the top.
// The cover at the left, "admit one", the song and its singer, the words
// under them; past the perforation, a stub with today's date and the time,
// and a barcode made from the song's name.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("", look.width, look.height)
    readonly property real h: look.height
    readonly property string title: look.card !== null ? look.card.title : ""

    property date now: new Date()

    Timer {
        interval: 30000
        running: true
        repeat: true
        onTriggered: look.now = new Date()
    }

    Rectangle {
        anchors.fill: parent
        color: "#fff4e4"
    }

    // The stub, a little darker.
    Rectangle {
        x: look.p.tear
        width: look.width - look.p.tear
        height: look.h
        color: "#f7e8d2"
    }

    // The band along the top of the ticket proper.
    Rectangle {
        width: look.p.tear
        height: Math.round(look.h * 0.045)
        color: look.card !== null ? Qt.darker(look.card.base, 1.15) : "#c44"
    }

    CardCover {
        x: look.p.ticketPad
        y: look.p.ticketPad
        width: look.p.ticketCover
        height: look.p.ticketCover
        radius: Math.round(look.h * 0.025)

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#888"
    }

    Column {
        x: look.p.ticketText
        y: look.h * 0.11
        width: look.p.tear - look.h * 0.08 - look.p.ticketText
        spacing: look.h * 0.01

        Text {
            text: "ADMIT ONE"
            color: "#d9452f"
            font.family: "Consolas"
            font.bold: true
            font.pixelSize: Math.round(look.h * 0.05)
            font.letterSpacing: (Math.round(look.h * 0.05)) * 0.35
        }

        Text {
            width: parent.width
            text: look.title
            color: "#2b2622"
            elide: Text.ElideRight
            font.family: "Bahnschrift"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.h * 0.1)
        }

        Text {
            width: parent.width
            text: look.card !== null ? look.card.artist : ""
            color: "#7c7166"
            elide: Text.ElideRight
            font.family: "Bahnschrift"
            font.pixelSize: Math.round(look.h * 0.055)
        }
    }

    // The perforation.
    Repeater {
        model: Math.max(0, Math.floor((look.h - look.p.notch * 2.4) / (look.h * 0.05)))

        Rectangle {
            required property int index

            x: look.p.tear - 1
            y: look.p.notch * 1.2 + index * look.h * 0.05
            width: 2
            height: look.h * 0.026
            color: "#cbb9a2"
        }
    }

    // The stub.
    Column {
        id: stub

        x: look.p.tear + look.h * 0.1
        y: look.h * 0.14
        width: look.width - look.p.tear - look.h * 0.2
        spacing: look.h * 0.008

        Text {
            text: "DATE"
            color: "#9c8f80"
            font.family: "Consolas"
            font.pixelSize: Math.round(look.h * 0.045)
            font.letterSpacing: (Math.round(look.h * 0.045)) * 0.25
        }

        Text {
            text: Qt.formatDate(look.now, "dd.MM.yyyy")
            color: "#2b2622"
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
            font.pixelSize: Math.round(look.h * 0.07)
        }

        Item { width: 1; height: look.h * 0.03 }

        Text {
            text: "TIME"
            color: "#9c8f80"
            font.family: "Consolas"
            font.pixelSize: Math.round(look.h * 0.045)
            font.letterSpacing: (Math.round(look.h * 0.045)) * 0.25
        }

        Text {
            text: Qt.formatTime(look.now, "HH:mm")
            color: "#2b2622"
            font.family: "Bahnschrift"
            font.weight: Font.DemiBold
            font.pixelSize: Math.round(look.h * 0.07)
        }
    }

    // A barcode from the song's name, the same for the same song.
    Row {
        id: barcode

        x: stub.x
        y: look.h - look.p.ticketPad - height - look.h * 0.07
        height: look.h * 0.17
        spacing: Math.max(1, Math.round(look.h * 0.006))

        Repeater {
            model: 26

            Rectangle {
                required property int index

                readonly property int code: {
                    const t = look.title.length > 0 ? look.title : "ticket";
                    return t.charCodeAt(index % t.length) * (index + 7);
                }

                width: Math.max(1, Math.round(look.h * (0.004 + 0.008 * (code % 3))))
                height: barcode.height
                color: "#2b2622"
            }
        }
    }

    Text {
        x: barcode.x
        y: barcode.y + barcode.height + look.h * 0.01
        text: {
            let n = 0;
            for (let i = 0; i < look.title.length; ++i) {
                n = (n * 31 + look.title.charCodeAt(i)) % 1000000007;
            }
            return "No. " + String(n).padStart(9, "0");
        }
        color: "#9c8f80"
        font.family: "Consolas"
        font.pixelSize: Math.round(look.h * 0.04)
    }
}
