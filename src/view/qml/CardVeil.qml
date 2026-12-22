import QtQuick

// The soft shade under words written straight on the wallpaper: the wallpaper
// itself, out of focus and in its own deep colour, with no edge anywhere. See
// card_veil.frag. It reaches past the card on every side.
Item {
    id: veil

    property Item card

    // By which share it is all there, and from which it goes: across, down.
    property vector4d held: Qt.vector4d(0.33, 0.66, 0.4, 0.62)
    property real blur: 60

    readonly property bool sees: veil.card !== null && veil.card.behind.length > 0

    Item {
        id: copy

        width: veil.width
        height: veil.height
        visible: false

        Repeater {
            model: veil.sees ? veil.card.behind : []

            ShaderEffectSource {
                required property Item modelData

                // Read again whenever the card moves or changes size.
                readonly property rect place: {
                    void (veil.card.x + veil.card.y + veil.card.width + veil.card.height);
                    const at = veil.card.mapToItem(modelData, veil.x, veil.y);
                    return Qt.rect(at.x, at.y, veil.width, veil.height);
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

        property var source: ShaderEffectSource {
            sourceItem: copy
            hideSource: false
            live: true
            smooth: true
            mipmap: true
            textureSize: Qt.size(Math.max(4, Math.ceil(veil.width / 3)), Math.max(4, Math.ceil(veil.height / 3)))
        }
        readonly property size reach: Qt.size(veil.blur / Math.max(1, veil.width), veil.blur / Math.max(1, veil.height))
        // The wallpaper's own colour, deep; a grey one's is grey.
        property color deep: {
            if (veil.card === null || veil.card.wallpaper.a <= 0) {
                return "#12161c";
            }
            const light = veil.card.wallBright;
            const rich = veil.card.wallSaturation;
            return Qt.hsla(veil.card.wallHue, rich < 0.08 ? rich : Math.min(0.92, rich * 1.6 + 0.28),
                           0.075 + 0.17 * light, 1);
        }
        property real amount: 0.3 + 0.04 * (veil.card !== null ? veil.card.wallBright : 0)
        property vector4d held: veil.held
        property real most: 0.17
        readonly property real across: Math.max(4, Math.ceil(veil.width / 3))

        fragmentShader: "qrc:/lw/view/card_veil.frag.qsb"
    }
}
