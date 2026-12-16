import QtQuick

// Letterpress poster: the kind a print shop set by hand from wood and
// metal type for a show in town. A red band across the top, the band's
// name in a fat serif as large as it goes, the song between stars, the
// line being sung between double rules, and the small print at the foot;
// the paper a little uneven where the ink sat heavy.
//
// Drawn on a poster of 580 by 820 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 580

    readonly property color navy: "#1c2a44"
    readonly property color red: "#d4382c"
    readonly property color paper: "#efe6d2"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    function noise(i) {
        const x = Math.sin(i * 127.1 + 311.7) * 43758.5453;
        return x - Math.floor(x);
    }

    Rectangle {
        anchors.fill: parent
        color: look.paper
    }

    // The paper's fibre.
    Repeater {
        model: 140
        Rectangle {
            required property int index
            x: look.noise(index) * look.w
            y: look.noise(index + 500) * look.h
            width: look.px(2 + look.noise(index + 900) * 5)
            height: look.px(1.5)
            rotation: look.noise(index + 1300) * 180
            color: Qt.rgba(0.45, 0.35, 0.2, 0.12)
        }
    }

    Rectangle {
        x: look.px(30)
        y: look.px(30)
        width: look.w - look.px(60)
        height: look.px(66)
        color: look.red

        Text {
            anchors.centerIn: parent
            text: "TONIGHT ONLY"
            color: look.paper
            font.family: "Bungee"
            font.pixelSize: Math.round(look.px(40))
        }
    }

    Text {
        x: look.px(30)
        y: look.px(118)
        width: look.w - look.px(60)
        height: look.px(300)

        text: look.card !== null && look.card.artist !== "" ? look.card.artist.toLocaleUpperCase() : "THE BAND"
        color: look.navy
        wrapMode: Text.WordWrap
        maximumLineCount: 3
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.round(look.px(28))
        lineHeight: 0.9
        font.family: "Abril Fatface"
        font.pixelSize: Math.round(look.px(110))
    }

    Text {
        x: look.px(30)
        y: look.px(436)
        width: look.w - look.px(60)
        horizontalAlignment: Text.AlignHCenter
        text: look.card !== null && look.card.title !== "" ? "★  " + look.card.title.toLocaleUpperCase() + "  ★" : ""
        color: look.red
        elide: Text.ElideMiddle
        font.family: "Oswald"
        font.weight: Font.Bold
        font.letterSpacing: look.px(4)
        font.pixelSize: Math.round(look.px(28))
    }

    component DoubleRule: Column {
        x: look.px(30)
        width: look.w - look.px(60)
        spacing: look.px(4)
        Rectangle { width: parent.width; height: look.px(3); color: look.navy }
        Rectangle { width: parent.width; height: look.px(3); color: look.navy }
    }

    DoubleRule { y: look.px(500) }
    DoubleRule { y: look.px(694) }

    Text {
        y: look.px(740)
        width: look.w
        horizontalAlignment: Text.AlignHCenter
        text: "DOORS 8 PM  ·  ADMISSION FREE"
        color: look.navy
        font.family: "Oswald"
        font.weight: Font.Bold
        font.letterSpacing: look.px(4)
        font.pixelSize: Math.round(look.px(24))
    }
}
