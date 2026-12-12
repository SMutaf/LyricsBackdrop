import QtQuick

import "card_specs.js" as Specs

// The booklet from inside a CD case, opened flat: two square pages, 120 mm
// each, stapled through the fold.
//
// The left page is the cover, to the edge. The right is the page with the
// words on it, set the way a booklet sets them: the singer in small spaced
// capitals at the head, the song's name under it in the book's serif, a
// short rule, the words, and a page number at the foot. The fold throws a
// shadow either way, the staples catch the light, and the paper is a warm
// off-white.
Item {
    id: look

    property Item card
    readonly property real h: look.height
    readonly property real w: look.width
    readonly property string title: look.card !== null ? look.card.title : ""
    readonly property string artist: look.card !== null ? look.card.artist : ""

    // A page number for the song, the same each time.
    readonly property int page: {
        let n = 0;
        for (let i = 0; i < look.title.length; ++i) {
            n = (n * 17 + look.title.charCodeAt(i)) % 23;
        }
        return 4 + n;
    }

    // The right-hand page.
    Rectangle {
        x: look.h
        width: look.w - look.h
        height: look.h
        color: "#f5f0e6"
    }

    // The cover, to the edge of the left-hand page.
    CardCover {
        width: look.h
        height: look.h
        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#777"
    }

    // The fold: dark in the crease, and the pages curving up out of it.
    Rectangle {
        x: look.h - look.h * 0.07
        width: look.h * 0.07
        height: look.h
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.32) }
        }
    }

    Rectangle {
        x: look.h
        width: look.h * 0.11
        height: look.h
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0.25, 0.2, 0.12, 0.22) }
            GradientStop { position: 0.35; color: Qt.rgba(0.25, 0.2, 0.12, 0.06) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // The far edge of the page, a little shaded where it lifts.
    Rectangle {
        x: look.w - look.h * 0.04
        width: look.h * 0.04
        height: look.h
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(0.25, 0.2, 0.12, 0.08) }
        }
    }

    // Two staples through the fold.
    Repeater {
        model: [0.26, 0.74]

        Rectangle {
            required property real modelData

            x: look.h - width / 2
            y: look.h * modelData - height / 2
            width: Math.max(2, Math.round(look.h * 0.012))
            height: look.h * 0.1
            radius: width / 2
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "#8f9196" }
                GradientStop { position: 0.5; color: "#e4e6ea" }
                GradientStop { position: 1.0; color: "#7c7e83" }
            }
        }
    }

    // The head of the page: the singer, the song, a rule.
    Text {
        id: singer

        x: look.h * 1.1
        width: look.w - look.h * 1.2
        y: look.h * 0.1
        text: look.artist.toUpperCase()
        elide: Text.ElideRight
        color: "#8c8276"
        font.family: "Georgia"
        font.pixelSize: Math.round(look.h * 0.032)
        font.letterSpacing: look.h * 0.008
    }

    Text {
        id: song

        x: singer.x
        width: singer.width
        y: singer.y + singer.height + look.h * 0.01
        text: look.title
        elide: Text.ElideRight
        color: "#1f1b16"
        font.family: "Georgia"
        font.italic: true
        font.pixelSize: Math.round(look.h * 0.07)
    }

    Rectangle {
        x: singer.x
        y: song.y + song.height + look.h * 0.025
        width: look.h * 0.12
        height: Math.max(1, Math.round(look.h * 0.004))
        color: "#b9ae9f"
    }

    Text {
        x: look.h
        width: look.w - look.h
        y: look.h * 0.91
        horizontalAlignment: Text.AlignHCenter
        text: String(look.page)
        color: "#a39a8d"
        font.family: "Georgia"
        font.pixelSize: Math.round(look.h * 0.03)
    }
}
