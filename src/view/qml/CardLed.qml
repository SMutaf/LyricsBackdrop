import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs
import "dotletters.js" as Dots

// A board of amber lamps behind glass in a dark aluminium frame, the kind that
// hangs over a station platform.
//
// Such boards are readable because their letters are made for the grid, and so
// it is here: nothing on it is a smooth face looked at through dots. The words
// are set in Jersey 10, a pixel face under the SIL Open Font Licence, at a size
// where each of its pixels is exactly one lamp (card_specs.js works the grid
// out from that), and everything smaller is in letters seven lamps tall that
// are drawn lamp by lamp (dotletters.js).
//
// Along the top are the song and its singer, sliding a lamp at a time when
// they do not fit, with the time at the right; in the middle the words, lit by
// the view on the same grid through the gap left for them; under them the line
// to come; and along the foot a row of lamps that fills as the song goes.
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

    readonly property color amber: look.card !== null ? look.card.keyed("#ffbb42", false) : "#ffbb42"
    // What is smaller is lit less, so that the words lead.
    readonly property color low: Qt.darker(look.amber, 1.38)

    property date now: new Date()

    Timer {
        interval: 15000
        running: true
        repeat: true
        onTriggered: look.now = new Date()
    }

    // Only the lamps, or the lamps standing out from the wallpaper, where what
    // is lit less would not be told from what is lit.
    readonly property bool bare: look.card !== null && look.card.bareBoard
    readonly property bool against: look.card !== null && look.card.against > 0

    // The frame, lit from above.
    // Shown and hidden by its opacity, not by visible: the card is drawn
    // into a layer, and an item hidden when that layer was made is not drawn
    // into it again when it is shown.
    Rectangle {
        opacity: look.bare ? 0 : 1
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#5b5f66" }
            GradientStop { position: 0.09; color: "#2e3136" }
            GradientStop { position: 0.5; color: "#1d1f23" }
            GradientStop { position: 0.92; color: "#2a2d31" }
            GradientStop { position: 1.0; color: "#141518" }
        }

        Rectangle {
            width: parent.width
            height: Math.max(1, Math.round(look.pitch * 0.25))
            color: Qt.rgba(1, 1, 1, 0.42)
        }
        // Its screws.
        Repeater {
            model: 4

            Rectangle {
                required property int index

                width: Math.round(look.p.ledFrame * 0.52)
                height: width
                radius: width / 2
                x: index % 2 === 0 ? Math.round(look.p.ledFrame * 0.26) : look.width - width - Math.round(look.p.ledFrame * 0.26)
                y: index < 2 ? Math.round(look.p.ledFrame * 0.26) : look.height - height - Math.round(look.p.ledFrame * 0.26)
                gradient: Gradient {
                    GradientStop { position: 0.0; color: "#b9bdc4" }
                    GradientStop { position: 0.6; color: "#5a5e65" }
                    GradientStop { position: 1.0; color: "#2b2d31" }
                }
            }
        }
    }

    // The face, matt black, set into the frame.
    Rectangle {
        opacity: look.bare ? 0 : 1
        x: look.p.ledFrame
        y: look.p.ledFrame
        width: look.width - look.p.ledFrame * 2
        height: look.height - look.p.ledFrame * 2
        radius: Math.round(look.p.ledFrame * 0.2)
        color: "#0a0806"

        // The words' own light in the glass.
        CardSheen {
            anchors.fill: parent
            outwards: true
            reach: Qt.size(0.56, 0.62)
            stops: Qt.vector4d(0, 0.6, 1, 1)
            c0: Qt.rgba(look.amber.r, look.amber.g, look.amber.b, 0.13)
            c1: Qt.rgba(look.amber.r, look.amber.g, look.amber.b, 0.055)
            c2: Qt.rgba(look.amber.r, look.amber.g, look.amber.b, 0)
        }
    }

    // A line of the small letters.
    component Small: Item {
        id: small

        property string says: ""
        // How far down the board its letters start, in lamps.
        property int row: 0
        property color colour: look.low
        readonly property var set: Dots.set(small.says, look.pitch)
        readonly property int columns: small.set !== null ? small.set.columns : 0

        y: small.row * look.pitch
        width: small.columns * look.pitch
        height: 7 * look.pitch

        Shape {
            ShapePath {
                strokeWidth: -1
                fillColor: small.colour
                PathSvg { path: small.set !== null ? small.set.path : "" }
            }
        }
    }

    // What the board shows, before it is lit.
    Item {
        id: board

        x: look.p.ledPanelX
        y: look.p.ledPanelY
        width: look.cols * look.pitch
        height: look.rows * look.pitch
        visible: false

        Small {
            id: clock

            row: 6
            x: (look.cols - 8 - columns) * look.pitch
            says: Qt.formatTime(look.now, "HH:mm")
        }

        // The song and its singer, sliding through a lamp at a time when
        // they are longer than the room left of the time.
        Item {
            id: marquee

            readonly property int room: look.cols - 8 - clock.columns - 8 - 8

            x: 8 * look.pitch
            width: marquee.room * look.pitch
            height: 15 * look.pitch
            clip: true

            property real travel: 0

            Small {
                id: name

                readonly property bool fits: name.columns <= marquee.room

                row: 6
                x: Math.round(marquee.travel) * look.pitch
                says: look.card === null ? ""
                      : look.card.capitals(look.card.artist === "" ? look.card.title
                                           : look.card.title + " - " + look.card.artist)
            }

            // A name in letters the board has not: a pixel face as near its
            // grid as such letters come.
            Text {
                readonly property real scaled: look.pitch / 4

                y: Math.round((6 - 2.933) * look.pitch)
                width: marquee.width / scaled
                transformOrigin: Item.TopLeft
                scale: scaled
                text: name.set === null ? name.says : ""
                color: look.low
                elide: Text.ElideRight
                font.family: "Micro 5"
                font.pixelSize: 44
            }

            SequentialAnimation on travel {
                running: look.playing && !name.fits
                loops: Animation.Infinite

                PauseAnimation { duration: 2500 }
                NumberAnimation {
                    from: 0
                    to: marquee.room - name.columns
                    duration: Math.max(1500, (name.columns - marquee.room) * 90)
                }
                PauseAnimation { duration: 2500 }
                NumberAnimation {
                    from: marquee.room - name.columns
                    to: 0
                    duration: Math.max(1500, (name.columns - marquee.room) * 90)
                }
            }
        }

        // The line to come, as much of it as fits, whole words of it.
        Small {
            readonly property string line: look.card !== null ? look.card.capitals(look.card.lineBy(1)) : ""

            row: 65
            x: Math.max(8, Math.round((look.cols - columns) / 2)) * look.pitch
            says: {
                const most = look.cols - 16;
                let text = line;
                for (let tries = 0; tries < 40; ++tries) {
                    const set = Dots.set(tries === 0 ? text : text + "...", 1);
                    if (set === null) {
                        return "";
                    }
                    if (set.columns <= most) {
                        return tries === 0 ? text : text + "...";
                    }
                    const cut = text.lastIndexOf(" ");
                    text = cut > 0 ? text.slice(0, cut) : text.slice(0, -4);
                }
                return "";
            }
        }

        // How far the song has gone, along the foot.
        Rectangle {
            x: 8 * look.pitch
            y: 77 * look.pitch
            width: (look.cols - 16) * look.pitch
            height: look.pitch
            opacity: look.against || look.bare ? 0 : 1
            color: Qt.darker(look.amber, 2.5)
        }
        Rectangle {
            x: 8 * look.pitch
            y: 77 * look.pitch
            width: Math.floor(look.progress * (look.cols - 16)) * look.pitch
            height: look.pitch
            color: look.amber
        }
        // The next lamp, coming on.
        Rectangle {
            readonly property real lamps: look.progress * (look.cols - 16)

            x: (8 + Math.floor(lamps)) * look.pitch
            y: 77 * look.pitch
            width: look.pitch
            height: look.pitch
            color: look.amber
            opacity: lamps - Math.floor(lamps)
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

    // The glass over it, with the sky in its upper part and the frame's shade
    // along its top.
    Item {
        opacity: look.bare ? 0 : 1
        x: look.p.ledFrame
        y: look.p.ledFrame
        width: look.width - look.p.ledFrame * 2
        height: look.height - look.p.ledFrame * 2

        CardSheen {
            anchors.fill: parent
            degrees: 172
            stops: Qt.vector4d(0, 0.36, 0.365, 1)
            c0: Qt.rgba(1, 1, 1, 0.085)
            c1: Qt.rgba(1, 1, 1, 0.02)
            c2: Qt.rgba(1, 1, 1, 0)
            c3: Qt.rgba(1, 1, 1, 0)
        }
        CardEdge {
            anchors.fill: parent
            radius: Math.round(look.p.ledFrame * 0.2)
            blur: look.pitch * 2.6
            down: look.pitch * 1.2
            tone: Qt.rgba(0, 0, 0, 0.7)
        }
    }
}
