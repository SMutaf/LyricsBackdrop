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
//   glass     wide: the cover at the left running out into its own colour,
//             the words over that at the right, and rain on the glass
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

    // Whether there is rain on the glass.
    property bool rain: true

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

    readonly property color base: card.accent.a > 0 ? card.accent : "#5b6b8c"

    // The glass' ground: the cover's colour, quietened so white words read
    // on it, more of it the more the tint asks for.
    readonly property color glassMiddle: Qt.tint(Qt.darker(card.base, 1.9),
                                                 Qt.rgba(0.35, 0.3, 0.55, 0.35 * (1.0 - card.tint)))

    // Corners: paper is only a little round, a ticket and a note have their
    // own shape, and the rest are as round as asked.
    readonly property real corner: card.look === "polaroid" || card.look === "letter"
                                   || card.look === "minimal" || card.look === "note"
                                   ? Math.min(card.radius, 4)
                                   : card.look === "cd" ? Math.min(card.radius, 8)
                                   : card.radius

    // A note stuck on slightly crooked.
    rotation: card.look === "note" ? -1.6 : 0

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
        visible: false
        layer.enabled: true
    }

    MultiEffect {
        anchors.fill: parent

        visible: card.shadow > 0
        source: shadowShape
        autoPaddingEnabled: true

        shadowEnabled: true
        shadowColor: "black"
        shadowOpacity: card.shadow * 0.8
        shadowBlur: 1.0
        shadowVerticalOffset: Math.round(card.height * 0.02)
    }

    // --- the card, drawn once and then rounded --------------------------------

    Item {
        id: face

        anchors.fill: parent
        visible: false
        layer.enabled: true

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

        // Wide: the cover at the left, running out to the right into a
        // ground of its own colour, the words over that ground, and rain on
        // the glass in front of all of it.
        Item {
            anchors.fill: parent
            visible: card.look === "glass"

            // The ground: the cover's colour, one colour, so that where the
            // cover runs out into it there is nothing to show where.
            Rectangle {
                anchors.fill: parent
                color: card.glassMiddle
            }

            CardCover {
                width: card.height
                height: card.height

                art: card.artwork
                colour: card.base
            }

            Rectangle {
                x: card.height * 0.35
                width: card.height * 0.66
                height: card.height
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.45; color: Qt.rgba(card.glassMiddle.r, card.glassMiddle.g, card.glassMiddle.b, 0.6) }
                    GradientStop { position: 1.0; color: card.glassMiddle }
                }
            }

            // Light from above, over all of it alike.
            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.1) }
                    GradientStop { position: 0.5; color: "transparent" }
                    GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.22) }
                }
            }

            // The rain: drops scattered over the glass, the same ones every
            // time, each a little lens -- light at the top, a shadow under.
            Repeater {
                model: card.look === "glass" && card.rain ? 90 : 0

                Item {
                    id: drop

                    required property int index

                    // A number from nothing to one for this drop and this
                    // use of it, the same every time it is asked.
                    function at(salt) {
                        const v = Math.sin((drop.index + 1) * 12.9898 + salt * 78.233) * 43758.5453;
                        return v - Math.floor(v);
                    }

                    readonly property real side: card.height * (0.01 + 0.028 * Math.pow(drop.at(3), 2.0))

                    x: drop.at(1) * card.width
                    y: drop.at(2) * card.height
                    width: drop.side
                    height: drop.side * (1.0 + 0.35 * drop.at(4))

                    Rectangle {
                        anchors.fill: parent
                        anchors.topMargin: parent.height * 0.18
                        radius: width / 2
                        color: Qt.rgba(0, 0, 0, 0.16)
                    }

                    Rectangle {
                        anchors.fill: parent
                        anchors.bottomMargin: parent.height * 0.1
                        radius: width / 2
                        border.width: Math.max(1, width * 0.08)
                        border.color: Qt.rgba(1, 1, 1, 0.18)
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.28) }
                            GradientStop { position: 0.5; color: Qt.rgba(1, 1, 1, 0.05) }
                            GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.16) }
                        }
                    }
                }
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
                note: "CardNote.qml"
            })

            active: files[card.look] !== undefined
            source: active ? files[card.look] : ""
            onLoaded: item.card = card
        }
    }

    CardShape {
        id: rounded

        anchors.fill: parent
        look: card.look
        radius: card.corner
        tear: card.parts.tear
        notch: card.parts.notch
        cut: card.parts.cut
        visible: false
        layer.enabled: true
        layer.smooth: true
    }

    MultiEffect {
        anchors.fill: parent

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
            text: card.spinning ? "▶" : "❚❚"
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

        text: card.artist === "" ? card.title : card.title + " — " + card.artist
        color: Qt.rgba(0.33, 0.33, 0.33, 0.7)
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignRight
        font.family: "Ink Free"
        font.pixelSize: Math.round(card.fontPx * 0.62)
    }
}
