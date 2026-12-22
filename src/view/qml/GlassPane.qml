import QtQuick

// The pane the glass cards are made of: what is behind the card, seen through
// frosted glass that is clear and bent at its rounded edge (card_glass.frag).
// A card says how deep the edge is, how soft the frost and what the glass is
// tinted with; and what is set into it, a cover, for the light and the shade
// that throws on the glass round it.
//
// Told of nothing behind it, a dark ground in the cover's colour stands in.
Item {
    id: pane

    property Item card

    property real radius: 0
    property real bevel: 20
    property real frost: 12
    property color tintColour: "#1c1e24"
    property real tintAmount: 0.42
    property real tintUnderWords: 0
    property real wordsFrom: 0

    property vector4d coverBox: Qt.vector4d(0, 0, 0, 0)
    property color coverColour: "black"
    property real coverGlow: 0

    // Two drops run into one, in place of a box: see card_glass.frag.
    property vector4d drops: Qt.vector4d(0, 0, 0, 0)
    property real neck: 0

    readonly property bool seesThrough: pane.card !== null && pane.card.behind.length > 0

    Rectangle {
        anchors.fill: parent
        visible: !pane.seesThrough
        gradient: Gradient {
            GradientStop { position: 0.0; color: pane.card !== null ? Qt.lighter(pane.card.glassMiddle, 1.25) : "#2a2d33" }
            GradientStop { position: 1.0; color: pane.card !== null ? pane.card.glassMiddle : "#17191d" }
        }
    }

    // What is behind the card, copied a margin wider than it, so that the
    // frost has something to gather from past the edge.
    Item {
        id: copy

        readonly property real margin: Math.ceil(pane.frost * 2.4) + 8

        width: pane.width + margin * 2
        height: pane.height + margin * 2
        visible: false

        Repeater {
            model: pane.seesThrough ? pane.card.behind : []

            ShaderEffectSource {
                required property Item modelData

                // Where the card is on what is behind it. Read again whenever
                // the card moves or changes size.
                readonly property rect place: {
                    void (pane.card.x + pane.card.y + pane.card.width + pane.card.height);
                    const at = pane.card.mapToItem(modelData, -copy.margin, -copy.margin);
                    return Qt.rect(at.x, at.y, copy.width, copy.height);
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
        visible: pane.seesThrough

        property var backdrop: ShaderEffectSource {
            sourceItem: pane.seesThrough ? copy : null
            hideSource: false
            live: true
            smooth: true
            mipmap: true
        }

        property size size: Qt.size(width, height)
        property real radius: pane.radius
        property real margin: copy.margin
        property real bevel: pane.bevel
        property real frost: pane.frost
        property color tintColour: pane.tintColour
        property real tintAmount: pane.tintAmount
        property real tintUnderWords: pane.tintUnderWords
        property real wordsFrom: pane.wordsFrom
        property vector4d coverBox: pane.coverBox
        property color coverColour: pane.coverColour
        property real coverGlow: pane.coverGlow
        property vector4d drops: pane.drops
        property real neck: pane.neck

        fragmentShader: "qrc:/lw/view/card_glass.frag.qsb"
    }
}
