import QtQuick

// What the ink was told, drawn over the top of it.
//
// Off unless somebody turned it on. It exists because "the beat feels late"
// is not something two people can settle by looking: the three band levels
// and the beat that was heard are drawn here as numbers and as a strip that
// walks across, so a delay between a beat arriving and the ink answering it
// can be counted in frames.
Item {
    id: meter

    // The three bands, nought to one, and how hard the last beat landed.
    property real bass: 0
    property real mid: 0
    property real treble: 0

    property real beat: 0
    property real burst: 0

    // And what it has been doing over seconds rather than this instant.
    property real intensity: 0
    property real character: 0
    property real buildUp: 0
    property real drop: 0
    property bool silent: false

    // How many frames of history the strip holds.
    readonly property int frames: 120

    implicitWidth: 212
    implicitHeight: 196

    // The strip's samples, oldest first. Kept as a plain list and handed to
    // the repeater whole, because a list that is changed in place is a list
    // nothing notices.
    property var walked: []

    Timer {
        interval: 16
        running: meter.visible
        repeat: true

        onTriggered: {
            var next = meter.walked.slice(-(meter.frames - 1));
            next.push(meter.beat);
            meter.walked = next;
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#000000"
        opacity: 0.55
        radius: 4
    }

    Column {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        Row {
            spacing: 8

            // Lit the frame a beat is heard, so it can be matched against
            // the ink in the same frame of a recording.
            Rectangle {
                width: 14
                height: 14
                radius: 2
                color: "#ffffff"
                opacity: 0.12 + 0.88 * Math.min(1, meter.beat)
            }

            Text {
                text: "beat " + meter.beat.toFixed(2) + "  burst " + meter.burst.toFixed(2)
                color: "#ffffff"
                font.pixelSize: 11
                font.family: "monospace"
            }

            // Lit for as long as a drop is being let go of, which is the
            // one thing here worth being able to catch against a real
            // song by eye.
            Rectangle {
                width: 14
                height: 14
                radius: 7
                color: "#ff8282"
                opacity: meter.drop > 0.001 ? 0.25 + 0.75 * Math.min(1, meter.drop) : 0.1
            }
        }

        Repeater {
            model: [
                { "name": "bass", "level": meter.bass, "tint": "#7fb2ff" },
                { "name": "mid ", "level": meter.mid, "tint": "#9effc8" },
                { "name": "treb", "level": meter.treble, "tint": "#ffd98a" },

                // The music state. Loud for this song, held against
                // struck, and how far into a swell it is -- the three
                // that decide what the ink is doing at all, as opposed
                // to how hard it is twitching.
                { "name": "loud", "level": meter.intensity, "tint": "#c8b4ff" },
                { "name": "hit ", "level": meter.character, "tint": "#ffb4e1" },
                { "name": "swel", "level": meter.buildUp, "tint": "#b4ffd2" },
                { "name": "drop", "level": meter.drop, "tint": "#ff8282" }
            ]

            Row {
                required property var modelData

                spacing: 6

                Text {
                    text: modelData.name
                    color: "#ffffff"
                    font.pixelSize: 11
                    font.family: "monospace"
                }

                Rectangle {
                    width: 96
                    height: 10
                    color: "#ffffff"
                    opacity: 0.14

                    Rectangle {
                        width: parent.width * Math.max(0, Math.min(1, modelData.level))
                        height: parent.height
                        color: modelData.tint
                    }
                }

                Text {
                    text: modelData.level.toFixed(2)
                    color: "#ffffff"
                    font.pixelSize: 11
                    font.family: "monospace"
                }
            }
        }

        Text {
            text: meter.silent ? "nothing playing" : "playing"
            color: "#ffffff"
            opacity: meter.silent ? 0.55 : 0.85
            font.pixelSize: 11
            font.family: "monospace"
        }

        // The beats of the last two seconds, walking leftwards.
        Row {
            spacing: 0

            Repeater {
                model: meter.walked

                Rectangle {
                    required property var modelData

                    width: 1.5
                    height: 16
                    color: "#ffffff"
                    opacity: 0.1 + 0.9 * Math.min(1, modelData)
                }
            }
        }
    }
}
