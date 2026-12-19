import QtQuick
import QtQuick.Effects

import lw.view

import "card_specs.js" as Specs

// The card the words can sit in: the album art of the song that is playing,
// the words being sung under it, and what is playing along its foot.
//
// It holds nothing of its own. The art is the one the player hands over for
// the song that is on, and the words are drawn into the room this leaves
// for them by the view, live, as they are sung: a card is a frame, not a
// picture of a song, and nothing of it is kept or saved.
//
// It decides its own shape -- how wide against how tall, where the art goes,
// where the words go and in what type and ink -- and says so through the
// read-only properties near the top, which the view reads to place them.
//
//   vinyl     a black sleeve: the cover with a record half out from behind
//             it, the words in white under them, and how far through the
//             song with its name and singer along the bottom
//   polaroid  a photograph: the cover in a white frame with a deep foot, the
//             words written into the foot by hand, the song in a corner
//   letter    a letter: no cover, the words on old paper inside a double
//             border, the song's name at the head and the singer's seal in
//             red at the foot
//   glass     wide: dark clear glass over the wallpaper, the cover set into
//             it at the left and the words on it at the right
Item {
    id: card

    // --- what it is told -----------------------------------------------------

    property string look: "vinyl"

    // The art of the song that is playing and the colour taken from it.
    // Either may be missing; a card without them still looks like one.
    property url artwork
    property color accent: "transparent"

    // What is playing, and how far through it, from nothing to one.
    property string title: ""
    property string artist: ""
    property real progress: 0

    // How round, how much shadow, and how much of the cover's colour.
    property real radius: 14
    property real shadow: 0.6
    property real tint: 0.85

    // Whether a song is playing, which turns the record.
    property bool spinning: false

    // True while the card waits behind the last song's to be dealt: a look
    // that turns to the new album's colour can keep the old one till then,
    // and turn in sight.
    property bool waiting: false

    // Turned in space by the view, as a tape or a player is: drawn the way a
    // crooked card is, larger and with a clear margin, so that its edges
    // come out smooth rather than stepped once turned.
    property bool turned: false

    // What the music is doing, for the cards with a meter on them: bass,
    // mid, treble and the spectrum's bands, and whether anything is
    // listening at all. Null, and the meters rest.
    property var rhythm: null

    // How far through the words: the line being sung and how many there are.
    property int lineNumber: 0
    property int lineCount: 0

    // --- what it says about itself -------------------------------------------

    // All of it from the table the view reads too.
    readonly property var style: Specs.style(card.look)
    readonly property var parts: Specs.parts(card.look, card.width, card.height)

    readonly property real aspect: card.style.aspect
    readonly property real fontPx: card.parts.font
    readonly property string fontFamily: card.style.family
    readonly property int fontWeight: card.style.weight
    readonly property string textAlignment: card.style.align
    readonly property color ink: card.style.ink
    readonly property color inkQuiet: card.style.quiet
    readonly property rect wordsArea: Specs.wordsArea(card.look, card.width, card.height)

    // --- the parts, measured ---------------------------------------------------

    readonly property real pad: card.parts.pad
    readonly property real artSide: card.parts.artSide
    readonly property real artTop: card.parts.artTop
    readonly property real artLeft: card.parts.artLeft
    readonly property real photoSide: card.parts.photoSide
    readonly property real footHeight: card.parts.footHeight

    // Where its colour comes from: "own", as the card is drawn; "album",
    // the cover's; "custom", the one the user chose.
    // Only a card with a colour of its own, not the cover's, has one to
    // choose; the rest are the album's colour whatever was chosen.
    // An LED board with only its lit lamps: no frame, no dark lamps, no
    // shadow.
    property bool bare: false
    readonly property bool bareBoard: card.bare && card.look === "led"

    // An LED board's lamps: lit ones standing out from the wallpaper behind
    // each, and the unlit ones' colour and strength.
    property bool ledContrast: false
    property color unlitColour: "#ffb03d"
    property real unlitStrength: 0.07
    readonly property color unlit: card.bareBoard ? "transparent"
                                   : Qt.rgba(card.unlitColour.r, card.unlitColour.g, card.unlitColour.b,
                                             card.unlitStrength)
    readonly property bool standsOut: card.ledContrast && card.look === "led" && card.behind.length > 0

    property string colourChoice: "own"
    property string colourSource: "album"
    readonly property bool ownColour: ["cyber", "cybershard", "cybersign", "led", "hifi", "deck", "cassette"].indexOf(card.look) >= 0
    readonly property bool albumColour: ["vinyl", "glass", "terminal", "brutal", "tape", "tapeclear", "tapepocket",
                                         "player", "capsule",
                                                   "festival", "pass", "swiss", "float", "jukebox", "seven"].indexOf(card.look) >= 0
    readonly property string colourMode: card.ownColour ? card.colourChoice
                                       : card.albumColour && card.colourSource === "custom" ? "custom" : "own"
    // The colour chosen, kept apart for the two kinds of card.
    property color ownCustomColour: "#e2794f"
    property color pickedColour: "#e2794f"
    readonly property color customColour: card.ownColour ? card.ownCustomColour : card.pickedColour

    readonly property color album: card.accent.a > 0 ? card.accent : "#5b6b8c"

    // The colour the cards that take the cover's colour take: the cover's,
    // unless one was chosen.
    readonly property color base: card.colourMode === "custom" ? card.customColour
                                : card.blending ? card.harmonized(card.album) : card.album

    // --- blending with the desktop ---------------------------------------------

    // Asked for, and the wallpaper's colour, when there is one to blend with.
    property bool blend: false

    // The colours the cover is made of, lightest first, for the cards that
    // show them.
    property var palette: []
    // The sheet music's notes marching with the song, and the
    // psychedelic poster's rings turning; both may be stilled.
    property bool notesMove: true
    property bool hypnotic: true
    // Where the festival poster puts the cover.
    property string festivalCover: "backdrop"
    property color wallpaper: "transparent"
    // How much of the effect's full blur to use so that it reaches a given
    // share of the card's height. The effect's own reach stays at its
    // largest, 64 pixels: changed while it runs, the blur is lost and a hard
    // dark band is drawn round the card instead.
    function blurShare(share) {
        return Math.max(0.05, Math.min(1, card.height * share / 64));
    }

    readonly property bool blending: card.blend && card.wallpaper.a > 0 && !card.ownLight

    // The looks that blending leaves alone: screens and lamps, which give
    // light rather than catch the room's; glass, which already shows what
    // is behind it; and the flat, hard-edged graphic one, whose whole point
    // is that nothing about it is soft or lit. The settings keep the same
    // list, in property_schema.cpp, to offer the switch only where it works.
    readonly property bool ownLight: ["terminal", "cyber", "cybershard", "cybersign", "led", "glass", "brutal"].indexOf(card.look) >= 0

    // The wallpaper's hue, in turns, and how much colour it has.
    readonly property real wallHue: Math.max(0, card.wallpaper.hslHue)
    readonly property real wallSaturation: card.wallpaper.hslSaturation

    // A colour turned towards the wallpaper's hue: half the way, and never
    // more than fifteen degrees, so the cover's colour stays itself but
    // looks lit by the same room. A grey has no hue to turn.
    function harmonized(colour) {
        if (colour.hslSaturation < 0.08 || card.wallSaturation < 0.08) {
            return colour;
        }
        let gap = card.wallHue - colour.hslHue;
        gap -= Math.round(gap);
        const turn = Math.max(-15 / 360, Math.min(15 / 360, gap / 2));
        let hue = colour.hslHue + turn;
        hue -= Math.floor(hue);
        return Qt.hsla(hue, colour.hslSaturation, colour.hslLightness, colour.a);
    }

    // The shadow in the wallpaper's own darkest colour, not in black: a
    // shadow on a blue wall is a darker blue.
    readonly property color shadowTone: card.blending
                                        ? Qt.hsla(card.wallHue, Math.min(0.7, card.wallSaturation + 0.15), 0.08, 1)
                                        : "black"
    // The room's light falling on the card.
    readonly property color roomLight: card.blending
                                       ? Qt.hsla(card.wallHue, Math.min(0.85, card.wallSaturation + 0.2), 0.68, 1)
                                       : "transparent"

    // A colour a card is drawn in of its own -- an LED's amber, a deck's
    // lamps -- as the colour setting has it: as drawn; in the cover's hue,
    // as bright and as rich as drawn so it still reads; or the one chosen.
    // A colour that only shades the main one (keep) keeps its own
    // brightness whatever is chosen.
    function keyed(designed, keep) {
        const drawn = Qt.color(designed);
        if (card.colourMode === "own") {
            return drawn;
        }
        const from = card.colourMode === "custom" ? card.customColour : card.album;
        if (card.colourMode === "custom" && !keep) {
            return Qt.rgba(from.r, from.g, from.b, drawn.a);
        }
        if (from.hslSaturation < 0.08) {
            // A grey cover: keep the card's own colour, as a grey lamp is
            // no lamp at all.
            return card.colourMode === "custom"
                   ? Qt.hsla(drawn.hslHue, 0, drawn.hslLightness, drawn.a) : drawn;
        }
        return Qt.hsla(from.hslHue,
                       card.colourMode === "custom" ? from.hslSaturation : Math.max(0.55, drawn.hslSaturation),
                       drawn.hslLightness, drawn.a);
    }

    // The words' colours on the cards whose words are lit in the card's own
    // colour; the rest keep the ink of their paper or glass.
    readonly property color wordsInk: card.look === "led" ? card.keyed(card.style.ink, false)
                                    : card.look === "hifi" && card.colourMode !== "own"
                                      ? Qt.tint("#f6f6f6", Qt.rgba(card.glowColour.r, card.glowColour.g, card.glowColour.b, 0.25))
                                    : card.style.ink
    readonly property color wordsQuiet: card.look === "led" ? card.keyed(card.style.quiet, true)
                                      : card.look === "hifi" && card.colourMode !== "own"
                                        ? Qt.rgba(card.glowColour.r, card.glowColour.g, card.glowColour.b, 0.45)
                                      : card.style.quiet
    // The glow round words behind lit glass.
    readonly property color glowColour: card.keyed("#7fe0ff", false)

    // The glass' ground: the cover's colour, quietened so white words read
    // on it, more of it the more the tint asks for.
    // What is behind the card, from the back forward, for the glass to be
    // seen through. Empty, and the glass stands on the cover's colour.
    property var behind: []

    // The card is drawn into pictures that are then rounded, shadowed and,
    // for the note, turned. A card that stands straight is drawn one pixel
    // of the picture to one of the screen, which is as sharp as it can be:
    // anything else has to be shrunk again and softens. A turned one is
    // drawn at twice that and smoothed down, or its edges and letters step
    // from one row of pixels to the next.
    readonly property real sharpScale: card.rotation !== 0 || card.turned ? 2 : 1
    readonly property real bleed: card.rotation !== 0 || card.turned ? 4 : 0
    readonly property size sharpSize: Qt.size(Math.max(1, Math.ceil((card.width + card.bleed * 2) * Screen.devicePixelRatio * card.sharpScale)),
                                              Math.max(1, Math.ceil((card.height + card.bleed * 2) * Screen.devicePixelRatio * card.sharpScale)))
    readonly property bool seesThrough: card.look === "glass" && card.behind.length > 0

    // What the glass is tinted with: the cover's colour, deep, so that white
    // words read whatever is behind.
    readonly property color glassTint: Qt.tint("#282828", Qt.rgba(card.base.r, card.base.g, card.base.b, 0.18 * card.tint))

    // How far in from the glass' edge the cover sits.
    readonly property real glassInset: Math.round(card.height * 0.11)

    readonly property color glassMiddle: Qt.tint(Qt.darker(card.base, 1.9),
                                                 Qt.rgba(0.35, 0.3, 0.55, 0.35 * (1.0 - card.tint)))

    // Corners: paper is only a little round, a ticket and a note have their
    // own shape, and the rest are as round as asked.
    readonly property real corner: card.look === "polaroid" || card.look === "letter"
                                   || card.look === "minimal" || card.look === "note"
                                   || card.look === "booklet" || card.look === "strip"
                                   || card.look === "newspaper" || card.look === "setlist"
                                   || card.look === "festival" || card.look === "swiss"
                                   || card.look === "letterpress" || card.look === "zine"
                                   || card.look === "psych" || card.look === "palette"
                                   || card.look === "sheet"
                                   ? Math.min(card.radius, 4)
                                   : card.look === "brutal" || card.look === "receipt" ? 0
                                   : card.look === "cd" || card.look === "terminal"
                                     || card.look === "led" || card.look === "hifi"
                                   ? Math.min(card.radius, 8)
                                   : card.look === "cassette" ? Math.min(card.radius, Math.round(card.width * 0.018))
                                   : card.look === "holo" ? Math.min(card.radius, Math.round(card.width * 0.045))
                                   : card.look === "pocket" ? Math.round(card.width * 0.1)
                                   : card.look === "tape" ? Math.round(card.width * 0.04)
                                   : card.look === "tapeclear" ? Math.round(card.width * 0.035)
                                   : card.look === "tapepocket" ? Math.round(card.width * 0.05)
                                   : card.look === "player" ? Math.round(card.width * 0.05)
                                   // A pill: its ends half circles.
                                   : card.look === "capsule" ? card.height / 2
                                   : card.look === "pass" ? Math.round(card.width * 0.04)
                                   : card.look === "marquee" || card.look === "jukebox" || card.look === "vu"
                                   ? Math.min(card.radius, 10)
                                   // Nothing round them to round.
                                   : card.look === "float" || card.look === "seven" || card.look === "fold" ? 0
                                   : card.look === "deck" ? Math.min(card.radius, Math.round(card.width * 0.008))
                                   // A screen in a dark room: its edge is square.
                                   : card.look === "cinema" ? 0
                                   : card.look === "cybersign" ? Math.round(card.width * 0.02)
                                   : card.radius

    // A note stuck on slightly crooked, and a strip from a booth the other way.
    rotation: card.look === "note" ? -1.6 : card.look === "strip" ? 1.4
            : card.look === "setlist" ? -1.2 : card.look === "pass" ? -3
            : card.look === "zine" ? 2 : 0

    // Neo-brutalism throws no soft shadow but a hard block of black.
    readonly property bool hardShadow: card.look === "brutal"

    // The looks that are not a card but things lying on the wallpaper, each
    // casting its own shadow: no card's shadow round them.
    readonly property bool frameless: card.look === "float" || card.look === "seven" || card.look === "fold"

    // --- what is behind -------------------------------------------------------

    // What is on the desktop exactly where the card is, for an LED board
    // whose lamps stand out from it: the things behind, copied in order.
    Item {
        id: behindExact

        width: card.width
        height: card.height
        visible: false

        Repeater {
            model: card.standsOut ? card.behind : []

            ShaderEffectSource {
                required property Item modelData

                // Where the card is on it. Read again whenever the card
                // moves or changes size.
                readonly property rect place: {
                    void (card.x + card.y + card.width + card.height);
                    const at = card.mapToItem(modelData, 0, 0);
                    return Qt.rect(at.x, at.y, card.width, card.height);
                }

                anchors.fill: parent
                sourceItem: modelData
                sourceRect: place
                hideSource: false
                live: true
                smooth: true
            }
        }
    }
    ShaderEffectSource {
        id: behindPicture

        width: card.width
        height: card.height
        visible: false
        sourceItem: card.standsOut ? behindExact : null
        hideSource: false
        live: true
        smooth: true
    }
    // For the lamps: the picture, and how far they stand out from it.
    readonly property var behindLamps: behindPicture
    readonly property real against: card.standsOut ? 1 : 0

    // --- the shadow ------------------------------------------------------------

    CardShape {
        id: shadowShape

        anchors.fill: parent
        look: card.look
        radius: card.corner
        tear: card.parts.tear
        notch: card.parts.notch
        cut: card.parts.cut
        colour: "black"
    }

    // The shape as the shadows' source: a live copy that hides the shape
    // itself. Hidden outright, with a layer of its own, the shape was not
    // drawn again when the card changed size, and the shadow stayed at the
    // old size -- a hard dark band under a card made smaller.
    ShaderEffectSource {
        id: shadowSource

        anchors.fill: parent
        sourceItem: shadowShape
        hideSource: true
        live: true
        smooth: true
        visible: false
    }

    // The shadows are made again whenever the card has settled at a new
    // size: the effect keeps the size it was first drawn at, and a card
    // made larger got a hard dark band under it, a card made smaller a
    // shadow that stopped halfway down.
    property string shadowSize: ""

    Timer {
        id: shadowSettle

        interval: 150
        onTriggered: card.shadowSize = card.width + "x" + card.height
    }
    onWidthChanged: shadowSettle.restart()
    onHeightChanged: shadowSettle.restart()

    Repeater {
        model: card.shadowSize !== "" ? [card.shadowSize] : []

        Item {
            anchors.fill: parent

            MultiEffect {
                anchors.fill: parent

                visible: card.shadow > 0 && !card.hardShadow && !card.frameless
                opacity: card.bareBoard ? 0 : 1
                source: shadowSource
                autoPaddingEnabled: true

                shadowEnabled: true
                shadowColor: card.shadowTone
                shadowOpacity: card.shadow * (card.blending ? 0.95 : 0.8)
                // The blur made to the card's size: left at one fixed amount the
                // shadow is soft round a small card and tight round a large one,
                // and looks different at every size.
                shadowBlur: card.blurShare(0.06)
                blurMax: 64
                shadowVerticalOffset: Math.round(card.height * 0.02)
            }

            // Blending: where the card touches the desktop, a tight, darker shadow
            // under the soft one, so it sits on the wallpaper rather than over it.
            MultiEffect {
                anchors.fill: parent

                visible: card.blending && card.shadow > 0 && !card.hardShadow && !card.frameless
                source: shadowSource
                autoPaddingEnabled: true

                shadowEnabled: true
                shadowColor: card.shadowTone
                shadowOpacity: 0.6
                shadowBlur: card.blurShare(0.02)
                blurMax: 64
                shadowVerticalOffset: Math.max(1, Math.round(card.height * 0.004))
            }
        }
    }

    // Blending, under a card with no frame: a pane of frosted glass made of
    // the wallpaper itself -- what is behind, blurred, greyed a little and
    // darkened in its own colour -- so the words read on any wallpaper and
    // the pane is plainly part of this desktop.
    Item {
        id: mica

        readonly property real margin: Math.round(card.height * 0.06)

        x: -margin
        y: -margin
        width: card.width + margin * 2
        height: card.height + margin * 2
        // Not under the folded newspaper, which lies on the desktop itself.
        visible: card.blending && card.frameless && card.look !== "fold"

        Item {
            id: micaCopy

            anchors.fill: parent
            visible: false

            Repeater {
                model: mica.visible ? card.behind : []

                ShaderEffectSource {
                    required property Item modelData

                    readonly property rect place: {
                        void (card.x + card.y + card.width + card.height);
                        const at = card.mapToItem(modelData, -mica.margin, -mica.margin);
                        return Qt.rect(at.x, at.y, mica.width, mica.height);
                    }

                    anchors.fill: parent
                    sourceItem: modelData
                    sourceRect: place
                    hideSource: false
                    live: true
                    smooth: true
                }
            }
        }

        Item {
            id: micaLook

            anchors.fill: parent
            visible: false
            layer.enabled: true

            MultiEffect {
                anchors.fill: parent
                source: micaCopy
                blurEnabled: true
                blur: card.blurShare(0.12)
                blurMax: 64
                saturation: -0.6
            }
            Rectangle {
                anchors.fill: parent
                color: Qt.hsla(card.wallHue, Math.min(0.35, card.wallSaturation), 0.12, 1)
                opacity: 0.62
            }
            // The light from above, on the top of the pane.
            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.07) }
                    GradientStop { position: 0.4; color: "transparent" }
                }
            }
        }

        Item {
            id: micaShape

            anchors.fill: parent
            visible: false
            layer.enabled: true

            Rectangle {
                anchors.fill: parent
                radius: Math.round(card.height * 0.09)
            }
        }

        // Its shadow: a soft dark copy of its shape in the wallpaper's own
        // darkest colour, a little below it.
        Item {
            id: micaShadowShape

            anchors.fill: parent

            Rectangle {
                anchors.fill: parent
                anchors.margins: mica.margin * 0.6
                radius: Math.round(card.height * 0.09)
                color: card.shadowTone
            }
        }
        // Drawn from a live copy, as the card's own shadow is, so it follows
        // the card's size.
        ShaderEffectSource {
            id: micaShadowSource

            anchors.fill: parent
            sourceItem: micaShadowShape
            hideSource: true
            live: true
            visible: false
        }
        MultiEffect {
            y: Math.round(card.height * 0.03)
            width: parent.width
            height: parent.height
            source: micaShadowSource
            blurEnabled: true
            blur: card.blurShare(0.08)
            blurMax: 64
            opacity: 0.7
        }
        MultiEffect {
            anchors.fill: parent
            source: micaLook
            maskEnabled: true
            maskSource: micaShape
            maskThresholdMin: 0.5
            maskSpreadAtMin: 1.0
        }

        // A hairline round it, lit at the top.
        Rectangle {
            anchors.fill: parent
            radius: Math.round(card.height * 0.09)
            color: "transparent"
            border.width: 1
            border.color: Qt.rgba(1, 1, 1, 0.14)
        }
    }

    Rectangle {
        visible: card.hardShadow && card.shadow > 0
        x: Math.round(card.width * 0.035 * card.shadow)
        y: x
        width: card.width
        height: card.height
        color: "#0b0b0b"
    }

    // --- the card, drawn once and then rounded --------------------------------

    Item {
        id: face

        // As large as the card and a margin round it when it is turned, so
        // that the edge of what is drawn is the card's own soft edge and not
        // the edge of the square it is drawn on.
        x: -card.bleed
        y: -card.bleed
        width: card.width + card.bleed * 2
        height: card.height + card.bleed * 2
        visible: false
        layer.enabled: true
        layer.smooth: true
        layer.mipmap: card.sharpScale > 1
        layer.textureSize: card.sharpSize

        Item {
            x: card.bleed
            y: card.bleed
            width: card.width
            height: card.height

            // ---- vinyl

            Item {
                anchors.fill: parent
                visible: card.look === "vinyl"

                Rectangle {
                    anchors.fill: parent
                    // Near black, with a little of the cover's colour in it,
                    // more at the top than at the foot.
                    gradient: Gradient {
                        GradientStop {
                            position: 0.0
                            color: Qt.tint("#141414", Qt.rgba(card.base.r, card.base.g, card.base.b,
                                                              0.28 * card.tint))
                        }
                        GradientStop {
                            position: 1.0
                            color: Qt.tint("#0e0e0e", Qt.rgba(card.base.r, card.base.g, card.base.b,
                                                              0.06 * card.tint))
                        }
                    }
                }

                // The record, out from behind the sleeve to the right, turning.
                Item {
                    id: record

                    width: card.artSide * 0.95
                    height: width
                    x: card.artLeft + card.artSide * 0.45
                    y: card.artTop + (card.artSide - height) / 2

                    Rectangle {
                        anchors.fill: parent
                        radius: width / 2
                        color: "#060606"
                    }

                    Repeater {
                        model: 5

                        Rectangle {
                            required property int index

                            anchors.centerIn: parent
                            width: record.width * (0.92 - index * 0.09)
                            height: width
                            radius: width / 2
                            color: "transparent"
                            border.width: 1
                            border.color: Qt.rgba(1, 1, 1, 0.05)
                        }
                    }

                    // The label: the cover again, small and round.
                    CardCover {
                        anchors.centerIn: parent
                        width: record.width * 0.34
                        height: width
                        radius: width / 2

                        art: card.artwork
                        colour: card.base
                    }

                    Rectangle {
                        anchors.centerIn: parent
                        width: Math.max(3, record.width * 0.04)
                        height: width
                        radius: width / 2
                        color: "#121212"
                    }

                    RotationAnimation on rotation {
                        running: card.visible && card.look === "vinyl" && card.spinning
                        from: 0
                        to: 360
                        duration: 8000
                        loops: Animation.Infinite
                    }
                }

                // A shadow the sleeve throws on the record.
                Rectangle {
                    x: card.artLeft + card.artSide - 1
                    y: card.artTop
                    width: Math.round(card.artSide * 0.08)
                    height: card.artSide
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.55) }
                        GradientStop { position: 1.0; color: "transparent" }
                    }
                }

                CardCover {
                    x: card.artLeft
                    y: card.artTop
                    width: card.artSide
                    height: card.artSide

                    art: card.artwork
                    colour: card.base
                }

                // A faint sheen across the top of the sleeve.
                Rectangle {
                    x: card.artLeft
                    y: card.artTop
                    width: card.artSide
                    height: card.artSide * 0.45
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.1) }
                        GradientStop { position: 1.0; color: "transparent" }
                    }
                }
            }

            // ---- glass

            // Wide: a slab of dark, clear glass over the wallpaper, the cover
            // set into it at the left and the words on it at the right.
            //
            // Where the card is told what is behind it, that is seen through
            // the glass: bent in at the bevel, lightly frosted, tinted and lit
            // along the rim (card_glass.frag). Where it is not, a dark ground
            // in the cover's colour stands in for it.
            Item {
                anchors.fill: parent
                visible: card.look === "glass"

                Rectangle {
                    anchors.fill: parent
                    visible: !card.seesThrough
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Qt.lighter(card.glassMiddle, 1.25) }
                        GradientStop { position: 1.0; color: card.glassMiddle }
                    }
                }

                // What is behind the card, copied a margin wider than it so
                // that the bevel has something to bend in from and the frost
                // something to spread.
                Item {
                    id: behindCopy

                    readonly property real margin: Math.ceil(card.height * 0.06) + 8

                    width: card.width + margin * 2
                    height: card.height + margin * 2
                    visible: false

                    Repeater {
                        model: card.seesThrough ? card.behind : []

                        ShaderEffectSource {
                            required property Item modelData

                            // Where the card is on what is behind it. Read
                            // again whenever the card moves or changes size.
                            readonly property rect place: {
                                void (card.x + card.y + card.width + card.height);
                                const at = card.mapToItem(modelData, -behindCopy.margin, -behindCopy.margin);
                                return Qt.rect(at.x, at.y, behindCopy.width, behindCopy.height);
                            }

                            anchors.fill: parent
                            sourceItem: modelData
                            sourceRect: place
                            hideSource: false
                            live: true
                            smooth: true
                        }
                    }
                }

                ShaderEffect {
                    anchors.fill: parent
                    visible: card.seesThrough

                    property var backdrop: ShaderEffectSource {
                        sourceItem: card.seesThrough ? behindCopy : null
                        hideSource: false
                        live: true
                        smooth: true
                        mipmap: true
                    }

                    property size size: Qt.size(width, height)
                    property real radius: card.corner
                    property real margin: behindCopy.margin
                    property real bevel: Math.max(10, Math.min(width, height) * 0.16)
                    property real pull: Math.max(8, Math.min(width, height) * 0.2)
                    property real frost: Math.max(3, card.height * 0.045)
                    property color tintColour: card.glassTint
                    property real tintAmount: 0.46 + 0.16 * card.tint
                    property real vivid: 1.6
                    property real sheen: 1.0
                    property real shade: 0.18
                    property real rim: 0.85
                    property real lens: 0.55
                    property real split: 0.35
                    property real film: 1.0
                    // The rim's colours run once round the card in half a
                    // minute while it plays.
                    property real filmTurn: 0
                    NumberAnimation on filmTurn {
                        from: 0
                        to: 1
                        duration: 30000
                        loops: Animation.Infinite
                        running: card.seesThrough && card.spinning
                    }

                    fragmentShader: "qrc:/lw/view/card_glass.frag.qsb"
                }

                // The cover, set into the glass: square, rounded a little less
                // than the card, as sharp as the screen draws.
                CardCover {
                    x: card.glassInset
                    y: card.glassInset
                    width: card.height - card.glassInset * 2
                    height: card.height - card.glassInset * 2

                    radius: Math.max(4, card.corner - card.glassInset * 0.6)
                    art: card.artwork
                    colour: card.base
                }
            }

            // ---- polaroid

            Item {
                anchors.fill: parent
                visible: card.look === "polaroid"

                Rectangle {
                    anchors.fill: parent
                    color: "#fcfbf8"
                }

                Rectangle {
                    x: card.pad - 1
                    y: card.pad - 1
                    width: card.photoSide + 2
                    height: card.photoSide + 2
                    color: "#e6e3dc"
                }

                CardCover {
                    x: card.pad
                    y: card.pad
                    width: card.photoSide
                    height: card.photoSide

                    art: card.artwork
                    colour: card.base
                }
            }

            // ---- letter

            Item {
                anchors.fill: parent
                visible: card.look === "letter"

                Rectangle {
                    anchors.fill: parent
                    color: "#efe8d8"
                }

                // A little darker at the edges, the way old paper is.
                Rectangle {
                    anchors.fill: parent
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: Qt.rgba(0.4, 0.3, 0.15, 0.1) }
                        GradientStop { position: 0.15; color: "transparent" }
                        GradientStop { position: 0.85; color: "transparent" }
                        GradientStop { position: 1.0; color: Qt.rgba(0.4, 0.3, 0.15, 0.1) }
                    }
                }

                // The double border.
                Rectangle {
                    anchors.fill: parent
                    anchors.margins: Math.round(card.width * 0.045)
                    color: "transparent"
                    border.width: Math.max(2, Math.round(card.width * 0.006))
                    border.color: "#3a2e28"
                }

                Rectangle {
                    anchors.fill: parent
                    anchors.margins: Math.round(card.width * 0.045) + Math.max(5, Math.round(card.width * 0.014))
                    color: "transparent"
                    border.width: 1
                    border.color: "#3a2e28"
                }

                // The song's name at the head, and a rule under it.
                Text {
                    id: heading

                    x: card.wordsArea.x
                    width: card.wordsArea.width
                    y: card.height * 0.1
                    height: card.height * 0.09

                    text: card.title
                    color: "#241b15"
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font.family: "Georgia"
                    font.pixelSize: Math.round(card.fontPx * 1.3)
                    font.weight: Font.Bold
                }

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: heading.y + heading.height + card.height * 0.015
                    width: card.width * 0.28
                    height: 1
                    color: "#bab1a4"
                }

                // The singer's seal, in red, and their name beside it.
                Rectangle {
                    id: seal

                    readonly property real side: Math.round(card.width * 0.085)

                    x: card.width - card.width * 0.13 - seal.side
                    y: card.height - card.height * 0.1 - seal.side
                    width: seal.side
                    height: seal.side
                    radius: Math.max(2, Math.round(seal.side * 0.08))
                    color: "#8c2218"
                    visible: card.artist !== ""

                    Text {
                        anchors.centerIn: parent
                        text: card.artist.length > 0 ? card.artist.charAt(0).toUpperCase() : ""
                        color: "#efe8d8"
                        font.family: "Georgia"
                        font.pixelSize: Math.round(seal.side * 0.6)
                        font.weight: Font.Bold
                    }
                }

                Text {
                    anchors.right: seal.left
                    anchors.rightMargin: Math.round(card.width * 0.03)
                    anchors.verticalCenter: seal.verticalCenter
                    width: card.width * 0.55

                    text: card.artist
                    color: "#5a4e46"
                    elide: Text.ElideLeft
                    horizontalAlignment: Text.AlignRight
                    font.family: "Georgia"
                    font.italic: true
                    font.pixelSize: Math.round(card.fontPx * 0.75)
                }
            }

            // ---- the looks drawn in files of their own

            Loader {
                anchors.fill: parent

                readonly property var files: ({
                    minimal: "CardMinimal.qml",
                    cd: "CardCd.qml",
                    ticket: "CardTicket.qml",
                    cinema: "CardCinema.qml",
                    cyber: "CardCyber.qml",
                    cybershard: "CardCyberShard.qml",
                    cybersign: "CardCyberSign.qml",
                    note: "CardNote.qml",
                    cassette: "CardCassette.qml",
                    receipt: "CardReceipt.qml",
                    booklet: "CardBooklet.qml",
                    aura: "CardAura.qml",
                    led: "CardLed.qml",
                    terminal: "CardTerminal.qml",
                    pocket: "CardPocket.qml",
                    holo: "CardHolo.qml",
                    strip: "CardStrip.qml",
                    brutal: "CardBrutal.qml",
                    hifi: "CardHifi.qml",
                    newspaper: "CardNewspaper.qml",
                    tape: "CardTape.qml",
                    tapeclear: "CardTapeClear.qml",
                    tapepocket: "CardTapePocket.qml",
                    player: "CardPlayer.qml",
                    deck: "CardDeck.qml",
                    setlist: "CardSetlist.qml",
                    capsule: "CardCapsule.qml",
                    festival: "CardFestival.qml",
                    pass: "CardPass.qml",
                    swiss: "CardSwiss.qml",
                    float: "CardFloat.qml",
                    marquee: "CardMarquee.qml",
                    letterpress: "CardLetterpress.qml",
                    jukebox: "CardJukebox.qml",
                    zine: "CardZine.qml",
                    psych: "CardPsych.qml",
                    palette: "CardPalette.qml",
                    seven: "CardSeven.qml",
                    vu: "CardVu.qml",
                    sheet: "CardSheet.qml"
                })

                active: files[card.look] !== undefined
                source: active ? files[card.look] : ""
                onLoaded: item.card = card
            }

            // Blending: the room's light on the card, from the top and
            // fading down, and a little shade gathering at its foot, the
            // way light falls on paper lying on a desk.
            Rectangle {
                anchors.fill: parent
                visible: card.blending && !card.frameless
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(card.roomLight.r, card.roomLight.g, card.roomLight.b, 0.28) }
                    GradientStop { position: 0.5; color: "transparent" }
                    GradientStop { position: 1.0; color: Qt.rgba(card.shadowTone.r, card.shadowTone.g, card.shadowTone.b, 0.14) }
                }
            }
            // And the edge that faces the light, catching it.
            Rectangle {
                width: parent.width
                height: 1
                visible: card.blending && !card.frameless
                color: Qt.rgba(1, 1, 1, 0.5)
            }
        }
    }

    Item {
        id: rounded

        x: -card.bleed
        y: -card.bleed
        width: card.width + card.bleed * 2
        height: card.height + card.bleed * 2
        visible: false
        layer.enabled: true
        layer.smooth: true
        layer.mipmap: card.sharpScale > 1
        layer.textureSize: card.sharpSize

        CardShape {
            x: card.bleed
            y: card.bleed
            width: card.width
            height: card.height
            look: card.look
            radius: card.corner
            tear: card.parts.tear
            notch: card.parts.notch
            cut: card.parts.cut
        }
    }

    MultiEffect {
        x: -card.bleed
        y: -card.bleed
        width: card.width + card.bleed * 2
        height: card.height + card.bleed * 2

        source: face
        maskEnabled: true
        maskSource: rounded
        maskThresholdMin: 0.5
        maskSpreadAtMin: 1.0
    }

    // --- the foot: how far through, and what is playing ------------------------

    // On the dark cards: a thin line of how far through the song, and under
    // it a play mark, the song's name and its singer.
    Item {
        id: foot

        x: card.pad
        width: card.width - card.pad * 2
        y: card.height - card.pad - card.footHeight
        height: card.footHeight

        visible: card.look === "vinyl"

        Rectangle {
            id: track

            width: parent.width
            height: Math.max(2, Math.round(card.fontPx * 0.1))
            radius: height / 2
            color: Qt.rgba(1, 1, 1, 0.18)

            Rectangle {
                width: parent.width * Math.max(0, Math.min(1, card.progress))
                height: parent.height
                radius: parent.radius
                color: Qt.rgba(1, 1, 1, 0.9)

                Behavior on width {
                    NumberAnimation { duration: 400; easing.type: Easing.OutCubic }
                }
            }
        }

        Text {
            id: playMark

            anchors.left: parent.left
            anchors.verticalCenter: info.verticalCenter
            text: card.spinning ? "â–¶" : "âšâš"
            color: Qt.rgba(1, 1, 1, 0.8)
            font.pixelSize: Math.round(card.fontPx * 0.75)
        }

        Column {
            id: info

            anchors.left: playMark.right
            anchors.leftMargin: Math.round(card.fontPx * 0.6)
            anchors.right: parent.right
            y: track.height + Math.round(card.fontPx * 0.6)

            Text {
                width: parent.width
                text: card.title
                color: "#ffffff"
                elide: Text.ElideRight
                font.pixelSize: Math.round(card.fontPx * 0.8)
                font.weight: Font.Bold
            }

            Text {
                width: parent.width
                text: card.artist
                color: "#a8a8a8"
                elide: Text.ElideRight
                font.pixelSize: Math.round(card.fontPx * 0.66)
            }
        }
    }

    // On the polaroid: the song and its singer, small, in the frame's foot.
    Text {
        x: card.pad
        width: card.width - card.pad * 2
        y: card.height - card.pad * 0.7 - height

        visible: card.look === "polaroid"

        text: card.artist === "" ? card.title : card.title + " â€” " + card.artist
        color: Qt.rgba(0.33, 0.33, 0.33, 0.7)
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignRight
        font.family: "Ink Free"
        font.pixelSize: Math.round(card.fontPx * 0.62)
    }
}
