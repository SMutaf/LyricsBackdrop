import QtQuick

import "card_specs.js" as Specs

// Neo-brutalism: one flat, loud colour, thick black lines, hard black blocks
// for shadows, type set heavy and in capitals, nothing soft anywhere.
//
// The ground is whichever of a few flat colours lies nearest the cover's
// hue, so the card still answers the record without going muddy. A black bar
// across the top, the cover in a black frame with its own block of shadow,
// the song's name heavy beside it and the singer on a black tag, a black
// rule, the words, and a chunky bar at the foot for how far along.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property color base: look.card !== null ? look.card.base : "#5b6b8c"
    readonly property color black: "#0b0b0b"

    readonly property var palette: [
        { colour: "#ffd23f", hue: 0.13 }, { colour: "#ff8fab", hue: 0.95 },
        { colour: "#7bf1a8", hue: 0.4 }, { colour: "#8ec5ff", hue: 0.58 },
        { colour: "#ff9f45", hue: 0.07 }, { colour: "#c3a6ff", hue: 0.73 }
    ]

    readonly property color ground: {
        // A colour chosen is the ground as it is.
        if (look.card !== null && look.card.colourMode === "custom") {
            return look.card.customColour;
        }
        if (look.base.hslSaturation < 0.15 || look.base.hslHue < 0) {
            return look.palette[0].colour;
        }
        let best = look.palette[0];
        let nearest = 1.0;
        for (const entry of look.palette) {
            const apart = Math.abs(entry.hue - look.base.hslHue);
            const around = Math.min(apart, 1.0 - apart);
            if (around < nearest) {
                nearest = around;
                best = entry;
            }
        }
        return best.colour;
    }

    readonly property real line: Math.max(2, Math.round(look.w * 0.012))

    Rectangle {
        anchors.fill: parent
        color: look.ground
        border.width: look.line
        border.color: look.black
    }

    // The bar across the top.
    Rectangle {
        width: look.w
        height: look.w * 0.11
        color: look.black

        Text {
            x: look.w * 0.07
            anchors.verticalCenter: parent.verticalCenter
            text: "NOW PLAYING"
            color: look.ground
            font.family: "Consolas"
            font.bold: true
            font.pixelSize: Math.round(look.w * 0.045)
            font.letterSpacing: look.w * 0.006
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: look.w * 0.07
            anchors.verticalCenter: parent.verticalCenter
            text: look.card !== null && look.card.lineCount > 0
                  ? "■ " + String(look.card.lineNumber).padStart(2, "0") + "/" + look.card.lineCount : "■"
            color: look.ground
            font.family: "Consolas"
            font.bold: true
            font.pixelSize: Math.round(look.w * 0.045)
        }
    }

    // The cover, its frame and its block of shadow.
    Rectangle {
        x: look.w * 0.07 + look.w * 0.025
        y: look.w * 0.17 + look.w * 0.025
        width: look.w * 0.36
        height: width
        color: look.black
    }

    Rectangle {
        id: frame

        x: look.w * 0.07
        y: look.w * 0.17
        width: look.w * 0.36
        height: width
        color: look.black

        CardCover {
            anchors.fill: parent
            anchors.margins: look.line
            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }
    }

    Text {
        id: name

        x: look.w * 0.48
        y: look.w * 0.16
        width: look.w * 0.45
        height: look.w * 0.26
        text: look.card !== null ? look.card.title : ""
        color: look.black
        wrapMode: Text.WordWrap
        maximumLineCount: 3
        elide: Text.ElideRight
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.round(look.w * 0.04)
        lineHeight: 0.92
        font.family: "Segoe UI"
        font.weight: Font.Black
        font.capitalization: Font.AllUppercase
        font.pixelSize: Math.round(look.w * 0.066)
    }

    Rectangle {
        x: name.x
        y: Math.min(name.y + name.contentHeight + look.w * 0.025, frame.y + frame.height - height)
        width: Math.min(look.w * 0.45, tag.implicitWidth + look.w * 0.04)
        height: tag.implicitHeight + look.w * 0.016
        color: look.black

        Text {
            id: tag

            x: look.w * 0.02
            width: parent.width - look.w * 0.04
            anchors.verticalCenter: parent.verticalCenter
            text: look.card !== null ? look.card.artist : ""
            elide: Text.ElideRight
            color: look.ground
            font.family: "Consolas"
            font.bold: true
            font.capitalization: Font.AllUppercase
            font.pixelSize: Math.round(look.w * 0.036)
        }
    }

    // The rule above the words.
    Rectangle {
        y: look.w * 0.585
        width: look.w
        height: look.line
        color: look.black
    }

    // How far along: a white bar in a black frame, filled black.
    Rectangle {
        x: look.w * 0.07
        y: look.h - look.w * 0.13
        width: look.w * 0.86
        height: look.w * 0.06
        color: "#ffffff"
        border.width: look.line
        border.color: look.black

        Rectangle {
            width: parent.width * (look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0)
            height: parent.height
            color: look.black

            Behavior on width {
                NumberAnimation { duration: 400; easing.type: Easing.OutQuad }
            }
        }
    }
}
