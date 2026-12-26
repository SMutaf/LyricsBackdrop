import QtQuick

import "screens.js" as Screens

// The paper band round a Japanese record: pulled along by one line at a time in
// front of the sleeve, or bare until each word is sung and comes up on it. What is behind it is one of four: a plain sleeve with the cover
// printed on it, the record itself, the cover in large dots, or only its colours.
Item {
    id: root

    required property var s

    readonly property var tones: root.s.tones
    readonly property real at: root.s.k - 1 + Screens.out(root.s.age / 0.6)
    readonly property string look: root.s.options.look
    readonly property real sheet: Math.min(root.height * 0.87, root.width * 0.8)

    // The record stands high enough for the whole of its label to be seen.
    readonly property real disc: Math.min(root.height * 0.5, root.width * 0.36)
    readonly property real label: root.disc * 0.252
    readonly property real middle: root.height / 2 - root.disc * 0.074

    // Where the band is, and where on it the lines begin.
    readonly property real tall: 300
    readonly property real edge: root.look === "record" ? root.middle + root.label + 6
                               : root.look === "colours" ? (root.height - root.tall) / 2 : root.height / 2 + 20
    readonly property real from: mark.item !== null ? mark.x * 2 + mark.item.across : 0

    Rectangle { anchors.fill: parent; color: root.s.options.background }

    Loader {
        anchors.fill: parent
        sourceComponent: root.look === "record" ? record : root.look === "dots" ? dots
                       : root.look === "colours" ? colours : cover
    }

    component Under: Shade {
        soft: 46
        drop: 26
        tone: Qt.alpha(root.s.options.shade, 0.6)
    }

    Component {
        id: cover

        Item {
            Under { anchors.fill: paper }

            Rectangle {
                id: paper

                anchors.centerIn: parent
                width: root.sheet
                height: width
                color: root.s.options.paper

                // In the middle of what the band leaves free of it.
                Sleeve {
                    readonly property real free: root.edge - paper.y

                    y: (free - height) / 2
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: height * 1.54
                    height: free * 0.8
                    covers: false
                    source: root.s.art
                    picture: Component { CoverCard { tones: root.tones } }
                }
            }
        }
    }

    Component {
        id: record

        Item {
            Under { anchors.fill: turning; disc: true }

            Sleeve {
                id: turning

                x: root.width / 2 - root.disc
                y: root.middle - root.disc
                width: root.disc * 2
                height: width
                source: root.s.art
                picture: Component {
                    CoverRecord {
                        tones: root.tones
                        pixel: root.s.pixel
                        label: root.label
                        at: root.s.t
                    }
                }
            }
        }
    }

    Component {
        id: dots

        Item {
            Under { anchors.fill: printed }

            Sleeve {
                id: printed

                anchors.centerIn: parent
                width: root.sheet
                height: width
                source: root.s.art
                picture: Component { CoverDots { tones: root.tones; pixel: root.s.pixel } }
            }
        }
    }

    Component {
        id: colours

        Sleeve {
            source: root.s.art
            picture: Component { CoverColours { tones: root.tones; pixel: root.s.pixel } }
        }
    }

    // The band's own shade, above it a little and below it more.
    Rectangle {
        width: root.width
        height: 14
        y: root.edge - height
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.alpha(root.s.options.shade, 0) }
            GradientStop { position: 1; color: Qt.alpha(root.s.options.shade, 0.22) }
        }
    }
    Rectangle {
        width: root.width
        height: 34
        y: root.edge + root.tall
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.alpha(root.s.options.shade, 0.42) }
            GradientStop { position: 0.35; color: Qt.alpha(root.s.options.shade, 0.16) }
            GradientStop { position: 1; color: Qt.alpha(root.s.options.shade, 0) }
        }
    }

    Rectangle {
        y: root.edge
        width: root.width
        height: root.tall
        color: root.s.options.band
        clip: true

        Rectangle { y: 14; width: parent.width; height: 8; color: root.s.options.stripes }
        Rectangle { y: parent.height - 22; width: parent.width; height: 8; color: root.s.options.stripes }

        // Over nothing but colours the cover is at the head of the band.
        Loader {
            id: mark

            x: 26
            y: 26
            width: height * 1.8
            height: root.tall - 2 * y
            active: root.look === "colours"
            sourceComponent: Sleeve {
                covers: false
                source: root.s.art
                picture: Component { CoverCard { tones: root.tones; toLeft: true } }
            }
        }

        Item {
            id: lane

            x: root.from
            width: root.width - x
            height: root.tall
            clip: x > 0

            Repeater {
                model: 2

                delegate: Said {
                    id: turn

                    s: root.s
                    hold: 9
                    rests: true
                    width: lane.width
                    height: root.tall
                    x: (turn.n - root.at) * lane.width
                    visible: turn.n >= 0 && Math.abs(turn.n - root.at) <= 1
                    opacity: 1

                    Words {
                        ahead: turn.coming
                        x: lane.width / 2
                        y: root.tall / 2 + 4
                        centred: true
                        text: root.s.capitals(turn.text)
                        pieces: turn.capitals
                        since: turn.since
                        takes: 0.34
                        cut: turn.telling
                        sink: (u, lead) => (1 - Screens.out(u, 3)) * lead * 1.1
                        face: "Oswald"
                        weight: 600
                        size: 168
                        room: lane.width - (lane.clip ? 130 : 220)
                        tall: 224
                        most: turn.text.length > 24 ? 2 : 1
                        lead: 1.16
                        color: turn.it.rest ? root.s.options.title : root.s.options.lyrics
                    }

                    // Where one length of the band is joined to the next.
                    Rectangle {
                        x: lane.width - 1.5
                        width: 3
                        height: root.tall
                        color: Qt.alpha(root.s.options.shade, 0.22)
                    }
                }
            }
        }
    }
}
