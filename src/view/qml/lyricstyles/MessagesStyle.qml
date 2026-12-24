import QtQuick
import QtQuick.Shapes
import "singing.js" as Singing

// The song as a conversation on a phone: each line a message that springs in
// from its own side and pushes the ones before it up. The other side is seen
// typing before it answers, a pause in the singing is a voice message, and
// the song itself is the first thing sent.
Sung {
    id: root

    frameWidth: 440
    frameHeight: 330
    weight: Font.Medium

    readonly property real column: Math.min(root.across - 16, 640)
    readonly property real leftEdge: (root.across - root.column) / 2
    readonly property real rightEdge: root.leftEdge + root.column
    readonly property real foot: root.down - 14
    readonly property real widest: Math.min(500, root.column * 0.82)

    // Ours are in the album's or the chosen colour, a little warmer at the top
    // of the screen than at the foot of it; theirs are dark.
    readonly property color theirs: "#2b2d34"
    readonly property color high: Singing.shifted(root.accent, 0.018, 0.02)
    readonly property color low: Singing.shifted(root.accent, -0.045, -0.06)
    readonly property color onOurs: Singing.brightness(root.accent) > 0.68 ? "#17181d" : "white"

    function shade(y) {
        return Singing.mixed(root.high, root.low, (y - root.foot + 280) / 280);
    }

    readonly property var messages: root.conversation(root.lines, root.widest,
                                                      root.lyrics ? root.lyrics.trackTitle : "",
                                                      root.lyrics ? root.lyrics.trackArtist : "")

    function conversation(lines, widest, title, artist) {
        const list = [];
        if (lines.length === 0) {
            return list;
        }
        if (title !== "") {
            const across = Math.max(root.wide(title) * 20, root.wide(artist) * 16);
            list.push({ kind: "song", mine: true, s: Math.min(0.35, lines[0].s - 0.6),
                        w: Math.min(widest, 106 + across), h: 78 });
        }
        // How many messages each side sends in a row.
        const runs = [2, 2, 1, 3, 1, 2, 2];
        let mine = false;
        let run = 0;
        let left = runs[0];
        for (const line of lines) {
            const placed = root.set(line.words, { size: 27, width: widest - 36, rows: 4, step: 1.26 });
            list.push({ kind: "line", mine: mine, s: line.s, line: line, placed: placed,
                        w: placed.width + 36, h: placed.height + 20,
                        whole: line.timed ? line.words[line.words.length - 1].s + 0.22 : line.s + 0.42 });
            if (line.rest >= 3) {
                list.push({ kind: "voice", mine: !mine, s: line.out + 0.4, e: line.next, w: 250, h: 54 });
                left = 1;
            }
            if (--left <= 0) {
                mine = !mine;
                left = runs[++run % runs.length];
            }
        }
        list.forEach((message, i) => {
            message.gap = i === 0 ? 0 : list[i - 1].mine === message.mine ? 4 : 15;
        });
        return list;
    }

    // The last one sent.
    readonly property int last: {
        let i = root.messages.length;
        while (i > 0 && root.messages[i - 1].s > root.now) {
            --i;
        }
        return i - 1;
    }

    // How far the other side's dots are up, before the first of their
    // messages in a row.
    readonly property real typing: {
        const next = root.messages[root.last + 1];
        const sent = root.messages[root.last];
        if (next === undefined || sent === undefined || next.mine || !sent.mine || next.kind !== "line") {
            return 0;
        }
        const from = Math.max(sent.s + 0.7, next.s - 1.5);
        return next.s - from > 0.4 ? Singing.out3((root.now - from) / 0.25) : 0;
    }

    // Where the foot of a message is, with every later one under it.
    function footOf(at) {
        let y = root.foot - root.typing * 53;
        for (let i = root.last; i > at; --i) {
            const later = root.messages[i];
            y -= (later.h + later.gap) * Singing.out5((root.now - later.s) / root.pace / 0.42);
        }
        return y;
    }

    // The little hook at a message's lower corner.
    component Hook: Shape {
        property color color
        property bool mine

        preferredRendererType: Shape.CurveRenderer
        width: 1
        height: 1

        ShapePath {
            fillColor: color
            strokeColor: "transparent"
            startX: mine ? -1 : 1
            startY: -21
            PathCubic {
                control1X: 0; control1Y: -9
                control2X: mine ? 3 : -3; control2Y: -3
                x: mine ? 9 : -9; y: 0.5
            }
            PathCubic {
                control1X: mine ? 1 : -1; control1Y: 1.5
                control2X: mine ? -8 : 8; control2Y: -1
                x: mine ? -14 : 14; y: -6
            }
        }
    }

    Item {
        x: root.leftEdge
        y: root.foot - 38
        width: 68
        height: 38
        visible: root.typing > 0.01
        opacity: root.typing
        scale: 0.6 + 0.4 * root.typing
        transformOrigin: Item.BottomLeft

        Rectangle {
            anchors.fill: parent
            radius: 19
            color: root.theirs
        }
        Hook {
            y: parent.height
            color: root.theirs
            mine: false
        }
        Repeater {
            model: root.typing > 0 ? 3 : 0
            Rectangle {
                required property int index
                readonly property real up: Math.max(0, Math.sin(root.now * 7 - index * 0.9))

                x: 20 + index * 14 - width / 2
                y: 19 - up * 3 - height / 2
                width: 8.4
                height: 8.4
                radius: 4.2
                color: Qt.rgba(1, 1, 1, 0.35 + 0.6 * up)
            }
        }
    }

    Repeater {
        model: 10

        delegate: Item {
            id: message

            required property int index

            readonly property int at: root.last - (((root.last - index) % 10) + 10) % 10
            readonly property var what: at >= 0 && at < root.messages.length ? root.messages[at] : null
            readonly property string kind: what ? what.kind : ""
            readonly property bool mine: what !== null && what.mine
            readonly property real since: what ? (root.now - what.s) / root.pace : 0
            readonly property real footY: what ? root.footOf(at) : 0

            // Only the last of a few in a row has the hook.
            readonly property real hook: {
                const next = at < root.last ? root.messages[at + 1] : undefined;
                return next !== undefined && next.mine === mine
                       ? 1 - Singing.out3((root.now - next.s) / 0.16) : 1;
            }
            readonly property color upper: mine ? root.shade(footY - height) : root.theirs
            readonly property color lower: mine ? root.shade(footY) : root.theirs
            readonly property color ink: mine ? root.onOurs : "white"
            readonly property real round: Math.min(20, height / 2)

            visible: what !== null && opacity > 0.01
            width: what ? what.w : 1
            height: what ? what.h : 1
            x: mine ? root.rightEdge - width : root.leftEdge
            y: footY - height + 22 * (1 - Singing.out3(since / 0.3))

            // Faint towards the top of the stage, and gone before it.
            opacity: Singing.clamp(since / 0.1) * Singing.clamp((footY - height - 4) / 46)
            transformOrigin: mine ? Item.BottomRight : Item.BottomLeft
            rotation: (mine ? 4.3 : -4.3) * (1 - Singing.spring(since, 1.7, 0.42))
            scale: 0.5 + 0.5 * Singing.spring(since, 2.5, 0.58)

            Rectangle {
                x: -1.5
                y: 1.5
                width: parent.width + 3
                height: parent.height + 3
                radius: message.round + 1.5
                color: "#26000000"
            }

            Hook {
                x: message.mine ? message.width : 0
                y: message.height
                visible: message.hook > 0.02
                color: message.lower
                mine: message.mine
                transform: Scale { xScale: message.hook }
            }

            Rectangle {
                anchors.fill: parent
                radius: message.round
                gradient: Gradient {
                    GradientStop { position: 0; color: message.upper }
                    GradientStop { position: 1; color: message.lower }
                }
            }

            // The song.
            Loader {
                active: message.kind === "song"
                sourceComponent: Item {
                    SungCover {
                        x: 9
                        y: 9
                        width: 60
                        height: 60
                        corner: 12
                        unit: root.unit
                        source: root.host.cover
                        ground: Singing.mixed(message.upper, message.lower, 0.5)
                        accent: root.theirs
                    }
                    Text {
                        x: 82
                        y: 15
                        width: message.width - 98
                        text: root.lyrics.trackTitle
                        elide: Text.ElideRight
                        color: message.ink
                        font.family: root.family
                        font.weight: Font.DemiBold
                        font.pixelSize: 20
                    }
                    Text {
                        x: 82
                        y: 41
                        width: message.width - 98
                        text: root.lyrics.trackArtist
                        elide: Text.ElideRight
                        opacity: 0.8
                        color: message.ink
                        font.family: root.family
                        font.pixelSize: 16
                    }
                }
            }

            // A pause, as somebody's voice.
            Loader {
                active: message.kind === "voice"
                sourceComponent: Item {
                    id: voice

                    readonly property real lasts: message.what ? message.what.e - message.what.s : 1
                    readonly property real played: Singing.clamp((root.now - (message.what ? message.what.s : 0) - 0.3)
                                                                 / Math.max(0.2, lasts - 0.5))
                    readonly property int remains: Math.max(0, Math.ceil(lasts * (1 - played)))

                    Rectangle {
                        x: 12
                        y: 11
                        width: 32
                        height: 32
                        radius: 16
                        color: message.ink

                        Rectangle { x: 10; y: 9.5; width: 4; height: 13; radius: 1; color: message.lower }
                        Rectangle { x: 18; y: 9.5; width: 4; height: 13; radius: 1; color: message.lower }
                    }
                    Repeater {
                        model: 27
                        Rectangle {
                            required property int index
                            readonly property real past: voice.played * 27 - index
                            readonly property real tall: (6 + 24 * Math.abs(Math.sin(index * 0.9) * 0.6
                                                                            + Math.sin(index * 2.3) * 0.4))
                                                         * (past > 0 && past < 1.6 ? 1.25 : 1)

                            x: 54 + index * 5.2
                            y: 27 - tall / 2
                            width: 3
                            height: tall
                            radius: 1.5
                            opacity: past > 0 ? 1 : 0.38
                            color: message.ink
                        }
                    }
                    Text {
                        x: message.width - 14 - width
                        y: 27 - height / 2
                        text: Math.floor(voice.remains / 60) + ":" + String(voice.remains % 60).padStart(2, "0")
                        opacity: 0.85
                        color: message.ink
                        font.family: root.family
                        font.pixelSize: 14
                    }
                }
            }

            // A line, each word springing up as it is sung.
            Repeater {
                model: message.kind === "line" ? message.what.placed.words : []

                delegate: SungWord {
                    id: word

                    required property var modelData

                    readonly property var line: message.kind === "line" ? message.what.line : null
                    readonly property real since: line ? root.since(line, modelData) : 0
                    readonly property real up: Singing.spring(since, 3, 0.55)
                    readonly property bool sungNow: line !== null && line.timed && message.at === root.last

                    sung: root
                    dressed: false
                    text: modelData.t
                    size: modelData.size
                    color: message.ink
                    x: 18 + modelData.x + (line ? message.what.placed.widths[modelData.row] : 0) / 2
                    y: message.height / 2 + modelData.y + 14 * (1 - up)
                    scale: 0.78 + 0.22 * up + (sungNow && since > 0
                                               ? 0.07 * (1 - Singing.clamp((root.now - modelData.e) / 0.2))
                                                 * Singing.clamp((root.now - modelData.s) / 0.1) : 0)
                    opacity: Singing.clamp(since / 0.1)
                }
            }

            // A ring goes out from a line once it is whole, and some of
            // theirs are liked.
            Rectangle {
                readonly property real past: message.kind === "line"
                                             ? (root.now - message.what.whole) / root.pace / 0.6 : 2
                readonly property real grow: 2 + 13 * Singing.out3(past)

                visible: past > 0 && past < 1
                anchors.fill: parent
                anchors.margins: -grow
                radius: message.round + grow
                color: "transparent"
                border.width: 1.6
                border.color: Qt.rgba(1, 1, 1, 0.5 * Singing.clamp(1 - past))
            }

            Rectangle {
                id: liked

                readonly property bool given: message.kind === "line" && !message.mine
                                              && message.what.line.n % 3 === 1
                readonly property real since: given ? (root.now - message.what.whole - 0.35) / root.pace : 0

                visible: given && since > 0
                x: message.width - 16
                y: -12
                width: 28
                height: 28
                radius: 14
                color: "#45474f"
                scale: Singing.spring(since, 2.8, 0.45)

                Shape {
                    preferredRendererType: Shape.CurveRenderer
                    x: 14
                    y: 15
                    ShapePath {
                        fillColor: "#ff6b7d"
                        strokeColor: "transparent"
                        startX: 0
                        startY: 6
                        PathCubic { control1X: -11; control1Y: -1; control2X: -6; control2Y: -9; x: 0; y: -4 }
                        PathCubic { control1X: 6; control1Y: -9; control2X: 11; control2Y: -1; x: 0; y: 6 }
                    }
                }
            }
        }
    }
}
