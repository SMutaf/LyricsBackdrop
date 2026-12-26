import QtQuick

import "screens.js" as Screens

// An opened record sleeve: on the right an empty page with the line on it, in the
// cover's own dark unless another is chosen, and on the left one of four: the cover as
// a photograph put on the page, the record with the cover for its label, the cover in
// large dots from edge to edge, or the cover on a ground of its own colours. The words
// come up on the page with their line, or each as it is sung.
Item {
    id: root

    required property var s

    readonly property var tones: root.s.tones
    readonly property string look: root.s.options.look
    readonly property real fold: Math.min(root.height, root.width * 0.58)

    Rectangle { anchors.fill: parent; color: root.s.options.background }

    Loader {
        anchors.fill: parent
        sourceComponent: root.look === "record" ? record : root.look === "dots" ? dots
                       : root.look === "colours" ? colours : cover
    }

    component Page: Rectangle {
        width: root.fold
        height: root.height
        color: root.s.options.page
    }

    Component {
        id: cover

        Item {
            Page {
                Sleeve {
                    anchors.centerIn: parent
                    width: root.fold * 0.58
                    height: root.fold * 0.5
                    covers: false
                    source: root.s.art
                    picture: Component {
                        CoverCard {
                            tones: root.tones
                            edge: 16
                            paper: "#fbfaf6"
                            shade: Qt.alpha(root.s.options.shade, 0.5)
                        }
                    }
                }
            }
        }
    }

    Component {
        id: record

        Item {
            Page {
                Shade {
                    anchors.fill: turning
                    disc: true
                    soft: 40
                    drop: 24
                    tone: Qt.alpha(root.s.options.shade, 0.6)
                }

                Sleeve {
                    id: turning

                    anchors.centerIn: parent
                    width: root.fold * 0.815
                    height: width
                    source: root.s.art
                    picture: Component {
                        CoverRecord {
                            tones: root.tones
                            pixel: root.s.pixel
                            label: width * 0.1875
                            at: root.s.t
                        }
                    }
                }
            }
        }
    }

    Component {
        id: dots

        Item {
            Sleeve {
                width: root.fold
                height: root.height
                source: root.s.art
                picture: Component { CoverDots { tones: root.tones; pixel: root.s.pixel } }
            }
        }
    }

    Component {
        id: colours

        Item {
            Sleeve {
                anchors.fill: parent
                source: root.s.art
                picture: Component {
                    CoverColours {
                        tones: root.tones
                        pixel: root.s.pixel
                        page: root.s.options.background
                        most: 0.85
                        by: 0.62
                    }
                }
            }

            Sleeve {
                x: (root.fold - width) / 2
                y: (root.height - height) / 2
                width: root.fold * 0.56
                height: root.fold * 0.5
                covers: false
                source: root.s.art
                picture: Component {
                    CoverCard {
                        tones: root.tones
                        shade: "#73000000"
                        soft: 48
                        drop: 24
                    }
                }
            }
        }
    }

    // The fold: the cover turns down into it and the page comes up out of it.
    Rectangle {
        x: root.fold - 70
        width: 160
        height: root.height
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#00000000" }
            GradientStop { position: 0.42; color: "#4d000000" }
            GradientStop { position: 0.45; color: "#24ffffff" }
            GradientStop { position: 0.5; color: "#42000000" }
            GradientStop { position: 1; color: "#00000000" }
        }
    }

    Repeater {
        model: 2

        delegate: Said {
            id: turn

            s: root.s
            rests: true
            fade: (turn.telling ? 1 : Screens.clamp(turn.age / 0.3)) * (1 - turn.leaving)

            Words {
                id: words

                ahead: turn.coming

                x: root.fold + 104
                y: root.height / 2 + (turn.telling ? 0 : 26 * (1 - Screens.out(turn.age / 0.45, 3)))
                text: turn.text
                pieces: turn.pieces
                since: turn.since
                takes: 0.45
                sink: u => 30 * (1 - Screens.out(u, 3))
                seen: u => Screens.clamp(u * 1.5)
                face: "Playfair Display"
                weight: 500
                size: 124
                room: root.width - root.fold - 104 - 66
                most: 4
                lead: 1.2
                color: root.s.options.lyrics
            }

            Text {
                x: root.fold + 106
                y: root.height / 2 + words.set.h / 2 + 24
                width: root.width - x - 66
                visible: turn.it.rest && root.s.title !== ""
                text: root.s.artist
                elide: Text.ElideRight
                color: root.s.options.artist
                font.family: "Playfair Display"
                font.weight: 500
                font.pixelSize: 44
                renderType: Text.CurveRendering
            }
        }
    }
}
