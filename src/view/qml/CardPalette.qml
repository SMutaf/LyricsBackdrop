import QtQuick

// Palette poster: the minimal album prints people hang on their walls --
// the cover large on white, a strip of five swatches of its colours under
// it, the song's name heavy, the band small, how far through as a bar, and
// the line being sung at the foot.
//
// The swatches are the colours the cover is really made of, lightest to
// darkest, each with its code written small on it, as on a printer's proof.
// Until the cover has been read, they are its colour and four kept close to
// it: lighter, warmer, deeper and darkest.
//
// Drawn on a print of 560 by 820 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 560

    readonly property color base: look.card !== null ? look.card.base : "#8a4f8f"
    readonly property real hue: look.base.hslHue < 0 ? 0.08 : look.base.hslHue
    readonly property real sat: look.base.hslSaturation < 0.08 ? 0.0 : Math.max(0.35, look.base.hslSaturation)

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    Rectangle {
        anchors.fill: parent
        color: "#f5f3ee"
    }

    CardCover {
        x: look.px(36)
        y: look.px(36)
        width: look.w - look.px(72)
        height: width
        art: look.card !== null ? look.card.artwork : ""
        colour: look.base
    }

    Row {
        x: look.px(36)
        y: look.px(536)

        Repeater {
            id: swatches

            model: look.card !== null && look.card.palette !== undefined && look.card.palette.length > 1
                   ? look.card.palette
                   : [
                       Qt.hsla((look.hue + 0.06) % 1, look.sat, 0.68, 1),
                       Qt.hsla((look.hue + 0.02) % 1, look.sat, 0.58, 1),
                       Qt.hsla(look.hue, look.sat, 0.46, 1),
                       Qt.hsla((look.hue + 0.96) % 1, look.sat * 0.8, 0.3, 1),
                       Qt.hsla((look.hue + 0.94) % 1, look.sat * 0.6, 0.14, 1)
                   ]
            Rectangle {
                id: swatch

                required property color modelData
                required property int index

                // Whole pixels, the last taking what is left over.
                width: swatch.index === swatches.count - 1
                       ? (look.w - look.px(72)) - Math.round((look.w - look.px(72)) / swatches.count) * (swatches.count - 1)
                       : Math.round((look.w - look.px(72)) / swatches.count)
                height: look.px(32)
                color: swatch.modelData

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: look.px(5)
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: look.px(3)
                    visible: parent.width > look.px(60)
                    text: swatch.modelData.toString().toUpperCase()
                    color: swatch.modelData.hslLightness > 0.6 ? Qt.rgba(0, 0, 0, 0.55) : Qt.rgba(1, 1, 1, 0.7)
                    font.family: "Space Mono"
                    font.pixelSize: Math.max(7, look.px(10))
                }
            }
        }
    }

    Text {
        x: look.px(36)
        y: look.px(588)
        width: look.w - look.px(170)
        height: look.px(66)
        text: look.card !== null ? look.card.title.toLocaleUpperCase() : ""
        color: "#111111"
        wrapMode: Text.WordWrap
        maximumLineCount: 2
        elide: Text.ElideRight
        verticalAlignment: Text.AlignVCenter
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.round(look.px(18))
        lineHeight: 0.92
        font.weight: Font.Black
        font.pixelSize: Math.round(look.px(42))
    }

    Text {
        x: look.w - look.px(36) - width
        y: look.px(596)
        text: look.card !== null && look.card.lineCount > 0
              ? String(look.card.lineNumber).padStart(2, "0") + " / " + String(look.card.lineCount).padStart(2, "0")
              : ""
        color: "#555555"
        font.family: "Space Mono"
        font.pixelSize: Math.round(look.px(20))
    }

    Text {
        id: band
        x: look.px(36)
        y: look.px(680)
        width: look.w - look.px(72)
        text: look.card !== null ? look.card.artist : ""
        color: "#555555"
        elide: Text.ElideRight
        font.pixelSize: Math.round(look.px(24))
    }

    // How far through: a thin rule with a thick part for what has played.
    Rectangle {
        x: look.px(36)
        y: look.px(726)
        width: look.w - look.px(72)
        height: look.px(3)
        color: "#111111"

        Rectangle {
            y: -look.px(3)
            width: parent.width * Math.max(0, Math.min(1, look.card !== null ? look.card.progress : 0))
            height: look.px(9)
            color: "#111111"
        }
    }
}
