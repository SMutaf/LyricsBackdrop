import QtQuick

// Floating: no card at all, the way the desktops people share most often
// show their music -- the words straight on the wallpaper, large and
// heavy, with a small cover and the song's name over them and a row of
// bars under them that move with the sound, all in one colour taken from
// the cover.
//
// Drawn on a frame of 1000 by 520 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1000

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#a58bd8"
    readonly property color tint: look.base.hslSaturation < 0.08 ? "#e6e6ee"
                                  : Qt.hsla(look.base.hslHue, Math.max(0.5, look.base.hslSaturation), 0.8, 1)

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 36
    }

    Row {
        y: look.px(24)
        spacing: look.px(22)

        CardCover {
            width: look.px(112)
            height: width
            radius: look.px(14)
            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: look.px(2)

            Text {
                width: look.w - look.px(140)
                text: look.card !== null ? look.card.title : ""
                color: "#ffffff"
                style: Text.Raised
                styleColor: Qt.rgba(0, 0, 0, 0.35)
                elide: Text.ElideRight
                font.weight: Font.ExtraBold
                font.pixelSize: Math.round(look.px(40))
            }
            Text {
                width: look.w - look.px(140)
                text: look.card !== null ? look.card.artist : ""
                color: look.tint
                style: Text.Raised
                styleColor: Qt.rgba(0, 0, 0, 0.35)
                elide: Text.ElideRight
                font.pixelSize: Math.round(look.px(30))
            }
        }
    }

    // The bars, low notes on the left, each following its own part of the
    // sound.
    Row {
        y: look.px(410)
        height: look.px(90)
        spacing: look.px(9)

        Repeater {
            model: 36

            Item {
                id: slot

                required property int index

                readonly property real lift: Math.min(1, 0.1 + 0.9 * bands.at(slot.index))

                width: look.px(18)
                height: look.px(90)

                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: Math.max(parent.width, parent.height * slot.lift)
                    radius: look.px(5)
                    color: look.tint
                    opacity: 0.92
                }
            }
        }
    }
}
