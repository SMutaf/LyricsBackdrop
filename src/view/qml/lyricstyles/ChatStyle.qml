import QtQuick

// The song as a conversation: each line a message bubble, the lines taking
// turns from the right and the left, the newest at the foot of the box.
//
// A line arrives the way a message does in a phone's messages. The lines on
// the left are the other side's: while the line before one of them is being
// sung, the other side is seen typing -- three dots in a small grey bubble on
// the left, pulsing one after another -- and their message takes the dots'
// place, popping out of its corner. The lines on the right are yours, and
// nobody sees themselves typing: yours are sent, rising from below into
// place. Either way everything above slides up to make room. It moves the
// same whatever transition the words were given, since this is how a
// conversation moves; only when nothing is shown does it stand still. The
// older a line, the fainter, and the box's top edge fades the last of them
// out. The bubbles on the right take the album's colour where there is one;
// those on the left are grey.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property int activeIndex: root.lyrics ? Math.max(0, root.lyrics.activeLineIndex) : 0
    readonly property bool moving: root.host !== null && root.host.animationsEnabled

    // How long a message takes to pop in and the others to make room: a
    // phone's, not the transition's.
    readonly property int popMs: root.host ? root.host.timed(380) : 380

    // Whether the other side is typing the next line: only theirs, on the
    // left, is ever seen. From a little way into the line being sung until
    // the next one arrives, when there is time for it.
    // line being sung until the next one arrives, when there is time for it.
    property bool typing: false
    readonly property bool hasNext: root.lyrics !== null && root.lyrics.activeLineIndex >= 0
                                    && root.lyrics.activeLineIndex + 1 < root.lyrics.lines.length
    readonly property bool nextOnRight: (root.activeIndex + 1) % 2 === 0

    function planTyping() {
        root.typing = false;
        typingStart.stop();
        if (!root.moving || !root.hasNext || root.nextOnRight || root.lyrics.paused) {
            return;
        }
        const gap = root.lyrics.activeLineEndMs - root.lyrics.activeLineStartMs;
        if (gap < 1400) {
            return;
        }
        const into = root.lyrics.positionNowMs() - root.lyrics.activeLineStartMs;
        typingStart.interval = Math.max(1, Math.max(gap * 0.45, 520) - into);
        typingStart.start();
    }

    Timer {
        id: typingStart
        onTriggered: root.typing = root.moving && root.hasNext && !root.nextOnRight && !root.lyrics.paused
    }
    Connections {
        target: root.lyrics
        function onActiveLineChanged() { root.planTyping(); }
        function onPlaybackChanged() { root.planTyping(); }
    }
    Component.onCompleted: root.planTyping()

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
            NumberAnimation { duration: root.popMs; easing.type: Easing.OutCubic }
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

                    // A new message pops out of its corner: from small and
                    // a little low, past its size and back, fading in as it
                    // comes.
                    transform: Translate { id: rise; y: 0 }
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

                        // Theirs pops out of its corner where the dots were;
                        // yours is sent, rising from below at nearly its size.
                        PropertyAction { target: bubble; property: "scale"; value: message.onRight ? 0.86 : 0.35 }
                        PropertyAction { target: bubble; property: "opacity"; value: 0 }
                        PropertyAction {
                            target: rise
                            property: "y"
                            value: message.size * (message.onRight ? 1.8 : 0.6)
                        }
                        ParallelAnimation {
                            NumberAnimation {
                                target: bubble
                                property: "scale"
                                to: 1.0
                                duration: root.popMs
                                easing.type: Easing.OutBack
                                easing.overshoot: 2.2
                            }
                            NumberAnimation {
                                target: bubble
                                property: "opacity"
                                to: 1.0
                                duration: root.popMs * 0.4
                            }
                            NumberAnimation {
                                target: rise
                                property: "y"
                                to: 0
                                duration: root.popMs
                                easing.type: Easing.OutCubic
                            }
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

        // The other side typing: three dots in a small grey bubble, each
        // swelling and brightening in turn.
        Item {
            id: typingRow

            width: column.width
            // Grows as the dots come; gone at once when the message comes,
            // which takes their place.
            property real grown: 0
            height: dots.height * typingRow.grown
            visible: typingRow.grown > 0.01
            clip: true

            NumberAnimation {
                id: growing
                target: typingRow
                property: "grown"
                to: 1
                duration: root.popMs * 0.6
                easing.type: Easing.OutCubic
            }
            Connections {
                target: root
                function onTypingChanged() {
                    if (root.typing) {
                        growing.restart();
                    } else {
                        growing.stop();
                        typingRow.grown = 0;
                    }
                }
            }

            Rectangle {
                id: dots

                readonly property real dot: root.fontPx * 0.32

                x: 0
                width: dot * 3 + dot * 0.7 * 2 + root.fontPx * 1.1
                height: root.fontPx * 1.55
                radius: height / 2
                color: Qt.rgba(0.22, 0.23, 0.27, 0.92)
                opacity: typingRow.grown
                scale: 0.6 + 0.4 * typingRow.grown
                transformOrigin: Item.BottomLeft

                Row {
                    anchors.centerIn: parent
                    spacing: dots.dot * 0.7

                    Repeater {
                        model: 3

                        Rectangle {
                            id: one

                            required property int index

                            width: dots.dot
                            height: width
                            radius: width / 2
                            color: "#ffffff"
                            opacity: 0.4

                            SequentialAnimation on opacity {
                                running: root.typing && root.moving
                                loops: Animation.Infinite
                                PauseAnimation { duration: one.index * 160 }
                                NumberAnimation { to: 1.0; duration: 260; easing.type: Easing.OutQuad }
                                NumberAnimation { to: 0.4; duration: 360; easing.type: Easing.InQuad }
                                PauseAnimation { duration: (2 - one.index) * 160 + 120 }
                            }
                            SequentialAnimation on y {
                                running: root.typing && root.moving
                                loops: Animation.Infinite
                                PauseAnimation { duration: one.index * 160 }
                                NumberAnimation { to: -dots.dot * 0.35; duration: 260; easing.type: Easing.OutQuad }
                                NumberAnimation { to: 0; duration: 360; easing.type: Easing.InQuad }
                                PauseAnimation { duration: (2 - one.index) * 160 + 120 }
                            }
                        }
                    }
                }
            }
        }
    }
}
