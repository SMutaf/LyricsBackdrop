import QtQuick

// The song as a conversation: each line a message bubble, the lines taking
// turns from the right and the left, the newest at the foot of the box.
//
// A line arrives the way a message does: its bubble grows in at the foot and
// everything above moves up to make room. The older a line, the fainter, and
// the box's top edge fades the last of them out. The bubbles on the right
// take the album's colour where there is one; those on the left are grey.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property bool moving: root.host !== null && root.host.animationsEnabled && root.words.durationMs > 0

    readonly property real fontPx: root.words ? Math.round(root.words.fontSizePx * root.words.activeScale * 0.85) : 18
    readonly property real pad: root.fontPx * 0.55

    // How many messages are kept on the screen.
    readonly property int kept: 8

    FontMetrics {
        id: measure

        font.family: root.words.fontFamily === "" ? Qt.application.font.family : root.words.fontFamily
        font.pixelSize: Math.max(1, root.fontPx)
        font.weight: root.words.fontWeight
    }

    // The size a message is set at: the size asked for, or less when its
    // longest word would not fit in a bubble -- a word cannot be broken, so
    // in a narrow box it ran out past the bubble's side -- or the bubble at
    // its tallest would not fit in the box.
    function fittedSize(text) {
        const base = root.fontPx;
        if (text.trim() === "" || root.width <= 0) {
            return base;
        }
        let longest = 0;
        for (const word of text.trim().split(/\s+/)) {
            longest = Math.max(longest, measure.advanceWidth(word));
        }
        const across = root.width * 0.78 / Math.max(1, longest + base * 1.1);
        const rows = Math.max(1, root.words.maxWrappedRows);
        const down = root.height * 0.95 / Math.max(1, rows * measure.height + base * 0.72);
        return Math.max(8, Math.floor(base * Math.min(1, across, down)));
    }

    // The right-hand bubbles' colour: the album's, deep enough for white
    // words, or a plain blue.
    readonly property color mine: {
        const accent = root.lyrics ? root.lyrics.accentColor : Qt.rgba(0, 0, 0, 0);
        if (accent.a <= 0 || accent.hslSaturation < 0.12) {
            return "#2f6bf0";
        }
        return Qt.hsla(accent.hslHue, Math.max(0.45, accent.hslSaturation), Math.min(0.45, accent.hslLightness), 1);
    }

    Column {
        id: column

        width: root.width
        spacing: root.fontPx * 0.4
        y: root.height - column.height - root.fontPx * 0.2

        Behavior on y {
            enabled: root.moving
            NumberAnimation { duration: root.words.durationMs; easing.type: root.host.easingType }
        }

        Repeater {
            model: root.lyrics ? root.lyrics.lines : []

            delegate: Item {
                id: message

                required property string modelData
                required property int index

                readonly property int age: root.activeIndex - message.index
                readonly property bool onRight: message.index % 2 === 0
                readonly property real size: root.fittedSize(message.modelData)
                readonly property real pad: message.size * 0.55

                // Only what has been sung, and only the last few.
                visible: message.age >= 0 && message.age < root.kept
                width: column.width
                height: bubble.height

                // Fainter with age, and gone at the box's top.
                readonly property real placedAt: column.y + message.y
                // Gone by the time it reaches the top: a message fades as it nears
                // the edge and has none of it left once any of it would be cut.
                opacity: Math.max(0, Math.min(1, message.placedAt
                                                 / Math.max(1, Math.min(root.words.edgeFadePx, bubble.height))))
                         * (message.age === 0 ? 1.0 : Math.max(0.25, 1.0 - 0.1 * message.age))

                Rectangle {
                    id: bubble

                    readonly property real most: root.width * 0.78

                    x: message.onRight ? root.width - width : 0
                    width: Math.min(bubble.most, label.implicitWidth + message.pad * 2)
                    height: label.height + message.pad * 1.3

                    color: message.onRight ? root.mine : Qt.rgba(0.22, 0.23, 0.27, 0.92)
                    radius: message.size * 0.85
                    bottomRightRadius: message.onRight ? message.size * 0.2 : message.size * 0.85
                    bottomLeftRadius: message.onRight ? message.size * 0.85 : message.size * 0.2

                    transformOrigin: message.onRight ? Item.BottomRight : Item.BottomLeft
                    scale: 1.0

                    // A new message grows in from its corner.
                    Component.onCompleted: bubble.scale = 1.0
                    Connections {
                        target: message
                        function onAgeChanged() {
                            if (message.age === 0 && root.moving) {
                                arrive.restart();
                            }
                        }
                    }

                    SequentialAnimation {
                        id: arrive

                        PropertyAction { target: bubble; property: "scale"; value: 0.6 }
                        NumberAnimation {
                            target: bubble
                            property: "scale"
                            to: 1.0
                            duration: root.words.durationMs
                            easing.type: Easing.OutBack
                        }
                    }

                    Text {
                        id: label
                        objectName: "lineLabel"

                        x: message.pad
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, bubble.most - message.pad * 2)

                        text: message.modelData
                        color: "#ffffff"
                        wrapMode: Text.WordWrap
                        maximumLineCount: Math.max(1, root.words.maxWrappedRows)
                        elide: Text.ElideRight

                        font.family: root.words.fontFamily === "" ? Qt.application.font.family : root.words.fontFamily
                        font.pixelSize: message.size
                        font.weight: root.words.fontWeight
                    }
                }
            }
        }
    }
}
