import QtQuick

// What the preview is hearing, in the window's header: a pair of level
// meters for the placeholder song, the left for its bass and the right for
// its mid and treble, a lamp that lights on the beat, and the tempo.
//
// The preview's sound is made up, and the looks move to it; this is where
// it can be seen, so a theme that seems to ignore the music can be told
// apart from a song that has gone quiet.
Rectangle {
    id: root

    property real levelLeft: 0
    property real levelRight: 0
    property real beat: 0
    property real tempo: 0

    // Whether the sound is playing at all. Still, the lamps go dark.
    property bool live: true

    // How many lamps in each row.
    property int segments: 16

    implicitWidth: row.implicitWidth + 18
    implicitHeight: 30

    radius: 5
    color: ui.field
    border.width: 1
    border.color: ui.line

    EditorPalette { id: ui }

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 9

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: "L\nR"
            color: ui.textDim
            font.family: ui.monoFont
            font.pixelSize: 8
            lineHeight: 1.0
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 2

            Repeater {
                model: 2

                delegate: Row {
                    id: meter

                    required property int index

                    readonly property real level: root.live ? (index === 0 ? root.levelLeft : root.levelRight) : 0

                    spacing: 2

                    Repeater {
                        model: root.segments

                        delegate: Rectangle {
                            required property int index

                            readonly property real at: (index + 1) / root.segments
                            readonly property real half: 0.5 / root.segments
                            readonly property bool lit: meter.level >= at - half

                            width: 5
                            height: 6
                            radius: 1

                            // Green, then amber, then red at the loud end,
                            // the way a desk's meters are.
                            color: !lit ? ui.ledOff
                                        : (at > 0.86 ? ui.ledRed : (at > 0.64 ? ui.ledAmber : ui.ledGreen))
                        }
                    }
                }
            }
        }

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            width: 6
            height: 6
            radius: 3
            color: root.live && root.beat > 0.5 ? ui.accent : ui.ledOff
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter

            Text {
                text: qsTr("Tempo")
                color: ui.textDim
                font.family: ui.monoFont
                font.pixelSize: 8
                font.capitalization: Font.AllUppercase
                font.letterSpacing: ui.labelSpacing
            }

            Row {
                spacing: 3

                Text {
                    text: root.live && root.tempo > 0 ? Math.round(root.tempo).toString() : "--"
                    color: ui.text
                    font.family: ui.monoFont
                    font.pixelSize: 12
                }

                Text {
                    anchors.baseline: parent.children[0].baseline
                    text: "bpm"
                    color: ui.textDim
                    font.family: ui.monoFont
                    font.pixelSize: 9
                }
            }
        }
    }
}
