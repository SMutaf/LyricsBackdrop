import QtQuick

import "card_specs.js" as Specs

// A board of amber lamps in a thin aluminium frame, the kind that hangs over
// a shop counter or a station platform.
//
// Such boards are readable because their letters are made for the grid: a
// pixel face where each pixel is one lamp, never a smooth face sampled by
// it. So it is here. The words are set in Jersey 10 and the name and the
// time in Micro 5, both pixel faces under the SIL Open Font Licence, each at
// a size where one of its pixels is exactly one lamp (card_specs.js works the
// grid out from that). Nothing is sampled between lamps, and every letter
// lands whole.
//
// The board has three things on it and room round each: the song and its
// singer along the top, sliding a lamp at a time when they do not fit, with
// the time at the right; the words, lit by the view on the same grid through
// the gap left for them; and a row of lamps along the foot that fills as the
// song goes.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("led", look.width, look.height)
    readonly property real pitch: look.p.ledPitch
    readonly property int cols: look.p.ledCols
    readonly property int rows: look.p.ledRows
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0.3
    readonly property rect words: Specs.wordsArea("led", look.width, look.height)

    readonly property color amber: look.card !== null ? look.card.keyed("#ffb33d", false) : "#ffb33d"

    // Micro 5 is drawn on 11 pixels to its size: set at 44 and scaled, each of
    // its pixels is four, and then one lamp.
    readonly property real smallScale: look.pitch / 4

    property date now: new Date()

    Timer {
        interval: 15000
        running: true
        repeat: true
        onTriggered: look.now = new Date()
    }

    readonly property bool bare: look.card !== null && look.card.bareBoard

    // The frame: an anodised aluminium profile, lit from above.
    // Shown and hidden by its opacity, not by visible: the card is drawn
    // into a layer, and an item hidden when that layer was made is not drawn
    // into it again when it is shown.
    Rectangle {
        opacity: look.bare ? 0 : 1
        anchors.fill: parent
        radius: look.p.ledFrame * 0.8
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#b9bdc3" }
            GradientStop { position: 0.5; color: "#8c9097" }
            GradientStop { position: 1.0; color: "#5e6167" }
        }
    }

    // The face, matt black, set into the frame.
    Rectangle {
        opacity: look.bare ? 0 : 1
        x: look.p.ledFrame
        y: look.p.ledFrame
        width: look.width - look.p.ledFrame * 2
        height: look.height - look.p.ledFrame * 2
        radius: 1
        color: "#060606"
        border.width: 1
        border.color: "#2a2b2e"
    }

    // What the board shows, before it is lit.
    Item {
        id: board

        x: look.p.ledPanelX
        y: look.p.ledPanelY
        width: look.cols * look.pitch
        height: look.rows * look.pitch
        visible: false

        // The time, at the right of the top row.
        Text {
            id: clock

            // The capitals' top on the board's third row.
            x: board.width - look.pitch * 2 - clock.implicitWidth * look.smallScale
            y: (2 - 2.933) * look.pitch
            transformOrigin: Item.TopLeft
            scale: look.smallScale

            text: Qt.formatTime(look.now, "HH:mm")
            color: look.amber
            font.family: "Micro 5"
            font.pixelSize: 44
        }

        // The song and its singer, sliding through a lamp at a time when
        // they are longer than the room left of the time.
        Item {
            id: marquee

            x: look.pitch * 2
            y: (2 - 2.933) * look.pitch
            width: clock.x - look.pitch * 4 - marquee.x
            height: name.implicitHeight * look.smallScale
            clip: true

            property real travel: 0

            Text {
                id: name

                readonly property real shownWidth: name.implicitWidth * look.smallScale
                readonly property bool fits: name.shownWidth <= marquee.width

                // A lamp at a time, as a board moves its letters.
                x: Math.round(marquee.travel / look.pitch) * look.pitch
                transformOrigin: Item.TopLeft
                scale: look.smallScale

                text: look.card === null ? "" : (look.card.artist === "" ? look.card.title.toLocaleUpperCase()
                                                 : (look.card.title + "  ·  " + look.card.artist).toLocaleUpperCase())
                color: look.amber
                font.family: "Micro 5"
                font.pixelSize: 44
            }

            SequentialAnimation on travel {
                running: look.playing && !name.fits
                loops: Animation.Infinite

                PauseAnimation { duration: 2500 }
                NumberAnimation {
                    from: 0
                    to: marquee.width - name.shownWidth
                    duration: Math.max(1500, (name.shownWidth - marquee.width) / look.pitch * 90)
                }
                PauseAnimation { duration: 2500 }
                NumberAnimation {
                    from: marquee.width - name.shownWidth
                    to: 0
                    duration: Math.max(1500, (name.shownWidth - marquee.width) / look.pitch * 90)
                }
            }
        }

        // How far the song has gone, along the third row from the foot.
        Rectangle {
            x: look.pitch * 2
            y: (look.rows - 3) * look.pitch
            width: Math.round(look.progress * (look.cols - 4)) * look.pitch
            height: look.pitch
            color: look.amber
        }
    }

    // And lit.
    DotMatrix {
        x: board.x
        y: board.y
        width: board.width
        height: board.height

        source: ShaderEffectSource {
            sourceItem: board
            hideSource: false
            live: true
        }

        pitch: look.pitch
        off: look.card !== null ? look.card.unlit : Qt.rgba(1.0, 0.69, 0.24, 0.07)
        against: look.card !== null ? look.card.against : 0
        behind: look.card !== null && look.card.against > 0 ? look.card.behindLamps : source
        within: look.card !== null && look.card.width > 0
                ? Qt.rect((x + look.x) / look.card.width, (y + look.y) / look.card.height,
                          width / look.card.width, height / look.card.height)
                : Qt.rect(0, 0, 1, 1)
        hole: Qt.rect(look.words.x - look.p.ledPanelX, look.words.y - look.p.ledPanelY,
                      look.words.width, look.words.height)
    }
}
