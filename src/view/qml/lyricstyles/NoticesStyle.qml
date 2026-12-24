import QtQuick
import "singing.js" as Singing

// Each line as a notice sliding down onto the pile, with the cover, the
// song's name and how long ago it came, and the older ones going away behind
// it one under another.
Sung {
    id: root

    frameWidth: 400
    frameHeight: 374
    weight: Font.DemiBold

    readonly property real wide1: Math.min(500, root.across - 24)

    // One row of words, or two for a song of long lines: the same for every
    // notice, so that the pile is even.
    readonly property real textWidth: root.wide1 - 106
    readonly property int rows: {
        const lines = root.lines;
        let tooLong = 0;
        for (const line of lines) {
            tooLong += root.wide(line.text) * 19 > root.textWidth ? 1 : 0;
        }
        return tooLong * 5 > lines.length ? 2 : 1;
    }
    readonly property real tall: root.rows === 1 ? 88 : 102
    readonly property real pileTop: (root.down - 3 * (root.tall + 10) - 24) / 2

    // How far the pile has come down for the last of them.
    readonly property real fallen: root.line === null ? -1
                                   : root.current - 1 + Singing.spring((root.now - root.line.s) / root.pace, 2.1, 0.68)

    Repeater {
        model: 7

        delegate: SungLine {
            id: notice

            sung: root
            places: 7
            behind: 6
            after: 100000

            readonly property real under: root.fallen - notice.at
            readonly property real deep: Math.max(0, under - 2)
            readonly property color ground: sungNow ? "#2c2e3a" : "#23252f"

            // Under the third the words are covered, and only its edge seen.
            readonly property real seen: Singing.clamp(3 - under)
            readonly property int ago: line ? Math.floor(root.now - line.s) : 0
            readonly property var placed: line ? root.set(line.words, { size: 23, width: root.textWidth,
                                                                        rows: root.rows, step: 1.2 }) : null

            x: (root.across - root.wide1) / 2
            y: root.pileTop + (under < 0 ? under * 40
                           : Math.min(2, under) * (root.tall + 10) + deep * 15)
            z: notice.at
            width: root.wide1
            height: root.tall
            scale: under < 0 ? 1 + Math.max(-2, under) * 0.14 : 1 - 0.055 * deep
            opacity: under < 0 ? Singing.clamp(1 + under * 1.6) : Singing.clamp(1.05 - 0.36 * deep)
            visible: shown && opacity > 0.01

            Rectangle {
                x: -5
                y: 2
                width: parent.width + 10
                height: parent.height + 9
                radius: 28
                color: "#14000000"
            }
            Rectangle {
                x: -2
                y: 1
                width: parent.width + 4
                height: parent.height + 4
                radius: 26
                color: "#2e000000"
            }
            Rectangle {
                anchors.fill: parent
                radius: 24
                color: notice.ground
                border.width: 1
                border.color: Qt.rgba(1, 1, 1, 0.1)
            }

            Item {
                anchors.fill: parent
                opacity: notice.seen
                visible: opacity > 0.01

                SungCover {
                    x: 16
                    y: (parent.height - height) / 2
                    width: 54
                    height: 54
                    corner: 13
                    unit: root.unit
                    source: root.host ? root.host.cover : ""
                    ground: notice.ground
                    accent: root.accent
                }
                Text {
                    x: 86
                    y: 14
                    width: parent.width - 86 - 20 - ago.width - 10
                    text: root.lyrics ? root.lyrics.trackTitle : ""
                    elide: Text.ElideRight
                    opacity: 0.62
                    color: "white"
                    font.family: root.family
                    font.weight: Font.DemiBold
                    font.pixelSize: 15
                }
                Text {
                    id: ago

                    x: parent.width - 20 - width
                    y: 15
                    text: notice.ago < 1 ? qsTr("now")
                          : notice.ago < 60 ? qsTr("%1s").arg(notice.ago) : qsTr("%1m").arg(Math.floor(notice.ago / 60))
                    opacity: 0.5
                    color: "white"
                    font.family: root.family
                    font.pixelSize: 14
                }

                Repeater {
                    model: notice.placed ? notice.placed.words : []

                    delegate: SungWord {
                        required property var modelData

                        readonly property real since: notice.since(modelData)
                        readonly property real lit: Singing.out3(since / 0.25)

                        sung: root
                        dressed: false
                        color: "white"
                        text: modelData.t
                        size: modelData.size
                        x: 86 + modelData.x + (notice.placed ? notice.placed.widths[modelData.row] : 0) / 2
                        y: 34 + (notice.height - 44) / 2 + modelData.y + (notice.timed ? 0 : 8 * (1 - lit))
                        scale: notice.timed ? 1 + 0.1 * Math.sin(Math.PI * Singing.clamp(since / 0.3)) : 1
                        opacity: notice.timed ? 0.34 + 0.66 * lit : lit
                    }
                }
            }
        }
    }
}
