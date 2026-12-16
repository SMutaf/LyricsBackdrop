import QtQuick

// Jukebox: the title strips behind a jukebox's glass, a record's two sides
// typed on a card and slotted in rows under a number. The strip in the
// middle is the song playing, lit and framed, the line being sung printed
// on it where the side's name would be; the strips above and below it are
// other records, made up, and always the same. Under them, the record
// turning and the selection that was pressed.
//
// Drawn on a panel of 640 by 560 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 640

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#d23b2e"
    readonly property color red: look.base.hslSaturation < 0.1 ? "#d23b2e"
                                 : Qt.hsla(look.base.hslHue, Math.max(0.6, look.base.hslSaturation), 0.46, 1)
    readonly property color blue: "#2f5e9e"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    // The panel: brushed chrome, lit from above.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#dadde2" }
            GradientStop { position: 0.5; color: "#b4b8bf" }
            GradientStop { position: 1.0; color: "#8e939c" }
        }
    }
    Repeater {
        model: 70
        Rectangle {
            required property int index
            y: index * look.h / 70
            width: look.w
            height: 1
            color: index % 2 === 0 ? Qt.rgba(1, 1, 1, 0.08) : Qt.rgba(0, 0, 0, 0.04)
        }
    }

    // A strip: a number on the left in its colour, the side's name, a rule,
    // and the band.
    component Strip: Rectangle {
        id: strip

        property string number: ""
        property string band: ""
        property string side: ""
        property bool current: false

        x: look.px(28)
        width: look.w - look.px(56)
        color: "#fff9ec"
        border.width: look.px(strip.current ? 4 : 2)
        border.color: strip.current ? look.red : "#c9b48a"

        Rectangle {
            visible: strip.current
            anchors.fill: parent
            anchors.margins: -look.px(7)
            color: "transparent"
            border.width: look.px(5)
            border.color: "#ffd54a"
        }

        Rectangle {
            x: strip.border.width
            y: strip.border.width
            width: look.px(76)
            height: parent.height - strip.border.width * 2
            color: strip.current ? look.red : look.blue

            Text {
                anchors.centerIn: parent
                text: strip.number
                color: "#ffffff"
                font.family: "Oswald"
                font.weight: Font.Bold
                font.pixelSize: Math.round(look.px(30))
            }
        }

        Text {
            visible: strip.side !== ""
            x: look.px(96)
            y: look.px(10)
            width: parent.width - look.px(112)
            horizontalAlignment: Text.AlignHCenter
            text: strip.side
            color: "#222222"
            elide: Text.ElideRight
            font.family: "Oswald"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.px(24))
        }

        Rectangle {
            x: look.px(96)
            y: parent.height - look.px(36)
            width: parent.width - look.px(112)
            height: look.px(3)
            color: strip.current ? look.red : look.blue
        }

        Text {
            x: look.px(96)
            y: parent.height - look.px(30)
            width: parent.width - look.px(112)
            horizontalAlignment: Text.AlignHCenter
            text: strip.band.toLocaleUpperCase()
            color: "#555555"
            elide: Text.ElideRight
            font.family: "Oswald"
            font.pixelSize: Math.round(look.px(20))
        }
    }

    Strip {
        y: look.px(26)
        height: look.px(86)
        number: "B4"
        side: "LOW TIDE"
        band: "Velvet Hours"
    }
    Strip {
        y: look.px(132)
        height: look.px(166)
        number: "B5"
        current: true
        band: look.card !== null ? look.card.title + "  ·  " + look.card.artist : ""
    }
    Strip {
        y: look.px(318)
        height: look.px(86)
        number: "B6"
        side: "ORBITAL"
        band: "Paper Moons"
    }

    // The record turning, and the selection.
    property real turn: 0
    FrameAnimation {
        running: look.playing
        onTriggered: look.turn = (look.turn + Math.min(0.1, Math.max(0, frameTime)) * 270) % 360
    }

    Rectangle {
        x: look.px(30)
        y: look.px(428)
        width: look.px(110)
        height: width
        radius: width / 2
        color: "#161616"

        CardCover {
            anchors.centerIn: parent
            width: parent.width * 0.62
            height: width
            radius: width / 2
            rotation: look.turn
            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }
        Rectangle {
            anchors.centerIn: parent
            width: look.px(8)
            height: width
            radius: width / 2
            color: "#161616"
        }
    }

    Column {
        x: look.px(160)
        y: look.px(446)

        Text {
            text: "SELECTION  B5"
            color: "#222222"
            font.family: "Space Mono"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.px(26))
        }
        Text {
            text: look.playing ? "●  PLAYING" : "❚❚  PAUSED"
            color: look.red
            font.family: "Space Mono"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.px(24))
        }
    }
}
