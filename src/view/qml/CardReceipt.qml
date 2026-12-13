import QtQuick
import QtQuick.Effects

import "card_specs.js" as Specs

// A till receipt: 80 mm thermal roll, torn off at both ends, printed in the
// printer's one grey and nothing else.
//
// What is playing is rung up the way a shop rings up a sale: the cover
// printed at the head the way a receipt prints a logo, in grey and a little
// burnt; the date and time; an order number made from the song's name; the
// song as the one item and its singer under it; the words as they are sung
// between two dashed rules; then how far along as lines out of the whole and
// a bar of hashes, a total, a barcode and a thank-you at the foot.
Item {
    id: look

    property Item card
    readonly property real u: look.width
    readonly property string title: look.card !== null ? look.card.title : ""
    readonly property string artist: look.card !== null ? look.card.artist : ""
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0
    readonly property int lineNumber: look.card !== null ? look.card.lineNumber : 0
    readonly property int lineCount: look.card !== null ? look.card.lineCount : 0

    readonly property color ink: "#232323"
    readonly property color faint: "#8d8c87"
    readonly property int small: Math.round(look.u * 0.045)
    readonly property int body: Math.round(look.u * 0.05)

    property date now: new Date()

    Timer {
        interval: 30000
        running: true
        repeat: true
        onTriggered: look.now = new Date()
    }

    // A number for the song, the same every time it plays.
    readonly property int code: {
        let n = 7;
        const t = look.title + look.artist;
        for (let i = 0; i < t.length; ++i) {
            n = (n * 31 + t.charCodeAt(i)) % 1000003;
        }
        return n;
    }

    function pad(text, size) {
        return (text + "                                        ").slice(0, size);
    }

    Rectangle {
        anchors.fill: parent
        color: "#f7f6f1"
    }

    // Thermal paper is never quite even: a little warmer down its middle.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0.45, 0.42, 0.35, 0.08) }
            GradientStop { position: 0.12; color: "transparent" }
            GradientStop { position: 0.88; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(0.45, 0.42, 0.35, 0.08) }
        }
    }

    // Torn paper curls a little at its ends and catches less light there:
    // a faint shade along the top and the foot.
    Repeater {
        model: 2

        Rectangle {
            required property int index

            width: look.width
            height: look.u * 0.07
            y: index === 0 ? 0 : look.height - height
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(0.35, 0.32, 0.26, index === 0 ? 0.13 : 0) }
                GradientStop { position: 1.0; color: Qt.rgba(0.35, 0.32, 0.26, index === 0 ? 0 : 0.13) }
            }
        }
    }

    // The head: the cover, printed in grey.
    Item {
        id: logo

        x: (look.u - width) / 2
        y: look.u * 0.085
        width: look.u * 0.34
        height: width
        visible: false
        layer.enabled: true

        CardCover {
            anchors.fill: parent
            art: look.card !== null ? look.card.artwork : ""
            colour: look.card !== null ? look.card.base : "#777"
        }
    }

    MultiEffect {
        anchors.fill: logo
        source: logo
        saturation: -1.0
        contrast: 0.35
        brightness: 0.06
        opacity: 0.9
    }

    // A dashed rule, as the printer draws one: a row of hyphens.
    component Dashes: Text {
        x: look.u * 0.08
        width: look.u * 0.84
        text: "- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -"
        clip: true
        color: look.faint
        font.family: "Consolas"
        font.pixelSize: look.small
    }

    component Row2: Item {
        property string label: ""
        property string value: ""
        property bool strong: false
        property int size: look.small

        x: look.u * 0.08
        width: look.u * 0.84
        height: leftText.height

        Text {
            id: leftText

            width: parent.width * 0.68
            text: parent.label
            elide: Text.ElideRight
            color: look.ink
            font.family: "Consolas"
            font.bold: parent.strong
            font.pixelSize: parent.size
        }

        Text {
            anchors.right: parent.right
            text: parent.value
            color: look.ink
            font.family: "Consolas"
            font.bold: parent.strong
            font.pixelSize: parent.size
        }
    }

    Text {
        x: 0
        width: look.u
        y: look.u * 0.47
        text: "*  NOW PLAYING  *"
        horizontalAlignment: Text.AlignHCenter
        color: look.ink
        font.family: "Consolas"
        font.bold: true
        font.pixelSize: Math.round(look.u * 0.062)
        font.letterSpacing: look.u * 0.004
    }

    Row2 {
        y: look.u * 0.565
        label: Qt.formatDate(look.now, "dd.MM.yyyy")
        value: Qt.formatTime(look.now, "HH:mm")
    }

    Row2 {
        y: look.u * 0.625
        label: "ORDER #" + String(look.code).padStart(7, "0")
        value: "TILL 01"
    }

    Dashes { y: look.u * 0.685 }

    Row2 {
        y: look.u * 0.735
        label: "1 x " + look.title
        value: "1.00"
        strong: true
        size: look.body
    }

    Text {
        x: look.u * 0.08 + look.u * 0.1
        width: look.u * 0.74
        y: look.u * 0.8
        text: look.artist
        elide: Text.ElideRight
        color: look.faint
        font.family: "Consolas"
        font.pixelSize: look.small
    }

    Dashes { y: look.u * 0.855 }

    // The words go here, between the rules.

    Dashes { y: look.u * 1.47 }

    Row2 {
        y: look.u * 1.525
        label: "LINE"
        value: look.lineCount > 0 ? String(look.lineNumber).padStart(2, "0") + "/" + look.lineCount : "--/--"
    }

    Row2 {
        y: look.u * 1.585
        label: "PLAYED"
        value: {
            const filled = Math.round(look.progress * 12);
            return "[" + "#".repeat(filled) + ".".repeat(12 - filled) + "]";
        }
    }

    Row2 {
        y: look.u * 1.665
        label: "TOTAL"
        value: Math.round(look.progress * 100) + "%"
        strong: true
        size: Math.round(look.u * 0.07)
    }

    // A barcode from the song's number.
    Row {
        id: barcode

        anchors.horizontalCenter: parent.horizontalCenter
        y: look.u * 1.79
        height: look.u * 0.12
        spacing: Math.max(1, Math.round(look.u * 0.008))

        Repeater {
            model: 30

            Rectangle {
                required property int index

                readonly property int bit: (look.code >> (index % 20)) ^ (index * 7)

                width: Math.max(1, Math.round(look.u * (0.005 + 0.007 * (bit % 3))))
                height: barcode.height
                color: look.ink
            }
        }
    }

    Text {
        width: look.u
        y: look.u * 1.925
        horizontalAlignment: Text.AlignHCenter
        text: "THANK YOU FOR LISTENING"
        color: look.ink
        font.family: "Consolas"
        font.pixelSize: look.small
        font.letterSpacing: look.u * 0.003
    }
}
