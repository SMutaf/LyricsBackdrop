import QtQuick

// Cyberpunk, as a data shard: a black chip with two corners cut away, acid
// green warning stripes down its edge, the cover printed in one ink -- grey
// tones tinted green -- an ID line, the song's name in heavy capitals, the
// singer, a barcode drawn from the song's name, the words, and a bar that
// fills as the song goes on.
//
// Drawn on a plate of 1040 by 680 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1040

    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.4
    readonly property color acid: look.card !== null ? look.card.keyed("#b6ff2e", false) : "#b6ff2e"
    readonly property color paper: "#f2ffe0"
    readonly property string title: look.card !== null ? look.card.title : ""

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    Rectangle {
        anchors.fill: parent
        color: "#0d0f0c"
    }

    // The warning stripes down the left edge.
    Item {
        width: look.px(92)
        height: look.h
        clip: true

        Repeater {
            model: Math.ceil(look.h / look.px(48)) + 4

            Rectangle {
                required property int index

                x: -look.px(40)
                y: (index - 2) * look.px(48)
                width: look.px(200)
                height: look.px(24)
                rotation: -45
                color: look.acid
                antialiasing: true
            }
        }
    }

    // The cover, in one ink.
    Item {
        x: look.px(140)
        y: look.px(60)
        width: look.px(340)
        height: width

        CardCover {
            anchors.fill: parent
            detail: 2
            art: look.card !== null ? look.card.artwork : ""
            colour: look.card !== null ? look.card.base : "#333"
        }
        // One ink: the cover's tones pressed towards the green. (No layer
        // effect: one inside the card's own picture is not drawn.)
        Rectangle {
            anchors.fill: parent
            color: "#0d0f0c"
            opacity: 0.25
        }
        Rectangle {
            anchors.fill: parent
            color: look.acid
            opacity: 0.42
        }
        // A fine screen of lines over the print.
        Repeater {
            model: Math.floor(parent.height / look.px(6))

            Rectangle {
                required property int index

                y: index * look.px(6)
                width: parent.width
                height: Math.max(1, look.px(2))
                color: "#0d0f0c"
                opacity: 0.35
            }
        }
    }

    // --- the shard's face ------------------------------------------------------

    Text {
        x: look.px(524)
        y: look.px(60)
        text: "SHARD 0x" + (look.title.length * 7 + 31).toString(16).toUpperCase() + "  ·  ENCRYPTED"
        color: look.acid
        font.family: "Space Mono"
        font.pixelSize: look.px(20)
        font.letterSpacing: look.px(5)
    }
    Text {
        x: look.px(524)
        y: look.px(98)
        width: look.w - look.px(584)
        height: look.px(140)
        text: look.title.toLocaleUpperCase()
        color: look.paper
        wrapMode: Text.WordWrap
        maximumLineCount: 2
        elide: Text.ElideRight
        fontSizeMode: Text.Fit
        minimumPixelSize: look.px(26)
        lineHeight: 0.95
        verticalAlignment: Text.AlignTop
        font.family: "Bungee"
        font.pixelSize: look.px(58)
    }
    Text {
        x: look.px(524)
        y: look.px(250)
        width: look.w - look.px(584)
        text: look.card !== null ? look.card.artist.toLocaleUpperCase() : ""
        color: look.acid
        elide: Text.ElideRight
        font.family: "Space Mono"
        font.bold: true
        font.pixelSize: look.px(26)
        font.letterSpacing: look.px(4)
    }

    // The barcode: bars of one to three widths, read off the song's name.
    Row {
        x: look.px(524)
        y: look.px(304)
        height: look.px(88)
        spacing: look.px(3)

        Repeater {
            model: 46

            Rectangle {
                required property int index
                readonly property int code: look.title.length > 0
                                            ? look.title.charCodeAt(index % look.title.length) + index * 7 : index * 13

                width: look.px(2 + code % 3 * 2)
                height: parent.height
                color: code % 5 === 0 ? "transparent" : look.paper
            }
        }
    }

    // How far the song has got.
    Rectangle {
        x: look.px(140)
        y: look.h - look.px(64)
        width: look.w - look.px(280)
        height: look.px(12)
        color: "#26301c"

        Rectangle {
            width: Math.round(parent.width * look.progress)
            height: parent.height
            color: look.acid
        }
    }
}
