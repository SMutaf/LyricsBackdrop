import QtQuick
import QtQuick.Effects

// Zine: a photocopied page of a punk fanzine. Its name cut out of big black
// letters, the cover run through the copier until it is only black and
// white, a scrap of tape holding it down, the words typed under it as they
// are sung, a note typed in the margin and a line scrawled in red marker.
//
// Drawn on a page of 580 by 800 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 580

    readonly property color base: look.card !== null ? look.card.base : "#ff3fa4"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    function noise(i) {
        const x = Math.sin(i * 127.1 + 311.7) * 43758.5453;
        return x - Math.floor(x);
    }

    Rectangle {
        anchors.fill: parent
        color: "#f4f2ee"
    }

    // The copier's toner: specks, and a grey band where the lid let in
    // light.
    Repeater {
        model: 110
        Rectangle {
            required property int index
            x: look.noise(index) * look.w
            y: look.noise(index + 700) * look.h
            width: look.px(1 + look.noise(index + 300) * 3)
            height: width
            radius: width / 2
            color: Qt.rgba(0, 0, 0, 0.25)
        }
    }
    Rectangle {
        x: look.w - look.px(26)
        width: look.px(26)
        height: look.h
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0) }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.16) }
        }
    }

    // The name, cut out: one word as it is, the other white on black.
    Row {
        x: look.px(22)
        y: look.px(22)
        rotation: -3

        Text {
            text: "LOUD"
            color: "#111111"
            font.family: "Archivo Black"
            font.pixelSize: Math.round(look.px(74))
        }
        Rectangle {
            width: zineWord.implicitWidth + look.px(16)
            height: zineWord.implicitHeight
            color: "#111111"

            Text {
                id: zineWord
                anchors.centerIn: parent
                text: "ZINE"
                color: "#f4f2ee"
                font.family: "Archivo Black"
                font.pixelSize: Math.round(look.px(74))
            }
        }
    }

    // The cover, photocopied.
    Item {
        x: look.px(40)
        y: look.px(128)
        width: look.px(330)
        height: width
        rotation: -4

        CardCover {
            id: photo
            anchors.fill: parent
            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
            detail: 2
            visible: false
            // Handed to the effect at the size the turned card is drawn
            // at, not at the screen's, so it is not blown up after.
            layer.enabled: true
            layer.smooth: true
            layer.textureSize: Qt.size(Math.ceil(width * Screen.devicePixelRatio * 2),
                                       Math.ceil(height * Screen.devicePixelRatio * 2))
        }
        MultiEffect {
            anchors.fill: photo
            source: photo
            saturation: -1.0
            contrast: 0.85
            brightness: 0.05
        }
    }

    // Tape over its corner.
    Rectangle {
        x: look.px(300)
        y: look.px(110)
        width: look.px(120)
        height: look.px(40)
        rotation: 24
        color: Qt.rgba(1, 1, 0.86, 0.62)
    }

    Text {
        x: look.px(392)
        y: look.px(210)
        width: look.px(170)
        rotation: 3
        text: "issue #4\n— " + (look.card !== null && look.card.artist !== "" ? look.card.artist.toLocaleLowerCase() : "the band")
              + " live. no barrier, no rules."
        color: "#111111"
        wrapMode: Text.Wrap
        font.family: "Special Elite"
        font.pixelSize: Math.round(look.px(22))
    }

    Text {
        x: look.w - look.px(240)
        y: look.h - look.px(86)
        rotation: -7
        text: "play it loud!"
        color: "#d11d1d"
        font.family: "Caveat Brush"
        font.pixelSize: Math.round(look.px(46))
    }
}
