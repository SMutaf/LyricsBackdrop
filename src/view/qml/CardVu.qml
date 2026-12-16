import QtQuick
import QtQuick.Shapes

// VU meter: one big level meter out of a studio desk, in a dark case. A
// backlit cream face with its scale and red zone, a needle that swings with
// the music as a real meter's does -- quick up, slow down -- and under the
// face the cover, the line being sung and the song's name.
//
// Drawn on a case of 660 by 460 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 660

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color base: look.card !== null ? look.card.base : "#c0281d"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    // The needle, read the way a studio meter reads: a loudness that
    // takes about a third of a second to come up or fall back, so the
    // needle swings with the music rather than shivering at every hit. And
    // set against how loud the song itself has lately been, the way an
    // engineer sets a desk's level: a loud song and a quiet one both swing
    // round nought, into the red on their peaks, instead of a loud one
    // leaning on the right-hand stop.
    QtObject {
        id: needle

        readonly property var rhythm: look.card !== null ? look.card.rhythm : null
        readonly property bool hearing: look.playing && needle.rhythm !== null && needle.rhythm.active
        readonly property real heard: needle.hearing
                                      ? (Number(0.8 * needle.rhythm.bass + 0.35 * needle.rhythm.mid
                                                + 0.15 * needle.rhythm.treble) || 0)
                                      : 0

        // The loudest of late: caught up with over a second or so, so that
        // a sudden peak still kicks the needle into the red, and slowly
        // forgotten.
        property real loudest: 0.4
        // Where the needle is, from nought (the left stop) to one (the right).
        property real value: 0

        property FrameAnimation swing: FrameAnimation {
            running: needle.hearing || needle.value > 0.002
            onTriggered: {
                const dt = Math.max(0, frameTime);
                needle.loudest = Math.max(0.35, needle.heard > needle.loudest
                                          ? needle.loudest + (needle.heard - needle.loudest) * (1 - Math.exp(-dt / 1.5))
                                          : needle.loudest * Math.exp(-dt / 4));
                // Nought on the scale -- four fifths of the way -- for
                // the song's usual loudness; past it on its peaks.
                const aim = needle.hearing ? Math.min(1.04, 0.8 * needle.heard / needle.loudest) : 0;
                needle.value += (aim - needle.value) * (1 - Math.exp(-dt / 0.065));
                if (!needle.hearing && needle.value <= 0.002) {
                    needle.value = 0;
                }
            }
        }
    }

    // The case.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#34302b" }
            GradientStop { position: 1.0; color: "#1f1c19" }
        }
    }

    // The face, lit from behind: warmer at its middle.
    Rectangle {
        id: face

        x: look.px(24)
        y: look.px(24)
        width: look.w - look.px(48)
        height: look.px(260)
        radius: look.px(8)
        clip: true
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#f6e6b4" }
            GradientStop { position: 1.0; color: "#e9cf86" }
        }

        // The arc's centre sits under the face; the needle turns about it.
        readonly property real cx: face.width / 2
        readonly property real cy: look.px(330)
        readonly property real r: look.px(250)

        // From -50 degrees (silence) to +50 (full); the red zone is the top
        // fifth.
        function at(t, out) {
            const a = (-50 + 100 * t) * Math.PI / 180;
            return Qt.point(face.cx + Math.sin(a) * (face.r + out), face.cy - Math.cos(a) * (face.r + out));
        }

        Shape {
            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: "#2a2520"
                strokeWidth: look.px(3)
                fillColor: "transparent"
                PathAngleArc {
                    centerX: face.cx; centerY: face.cy
                    radiusX: face.r; radiusY: face.r
                    startAngle: -140; sweepAngle: 100
                }
            }
            ShapePath {
                strokeColor: "#c0281d"
                strokeWidth: look.px(12)
                fillColor: "transparent"
                PathAngleArc {
                    centerX: face.cx; centerY: face.cy
                    radiusX: face.r + look.px(8); radiusY: radiusX
                    startAngle: -60; sweepAngle: 20
                }
            }
        }

        // The ticks and their numbers.
        Repeater {
            model: [[0, "-20"], [0.18, "-10"], [0.34, "-7"], [0.48, "-5"], [0.62, "-3"], [0.8, "0"], [1, "+3"]]

            Item {
                required property var modelData

                readonly property point inner: face.at(modelData[0], 0)
                readonly property point outer: face.at(modelData[0], look.px(20))
                readonly property point mark: face.at(modelData[0], look.px(44))

                Shape {
                    preferredRendererType: Shape.CurveRenderer
                    ShapePath {
                        strokeColor: modelData[0] >= 0.8 ? "#c0281d" : "#2a2520"
                        strokeWidth: look.px(3)
                        startX: inner.x; startY: inner.y
                        PathLine { x: outer.x; y: outer.y }
                    }
                }
                Text {
                    x: mark.x - width / 2
                    y: mark.y - height / 2
                    text: modelData[1]
                    color: modelData[0] >= 0.8 ? "#c0281d" : "#2a2520"
                    font.family: "Oswald"
                    font.pixelSize: Math.round(look.px(24))
                }
            }
        }

        Text {
            x: face.cx - width / 2
            y: look.px(168)
            text: "VU"
            color: "#2a2520"
            font.family: "Oswald"
            font.weight: Font.Bold
            font.pixelSize: Math.round(look.px(44))
        }

        // The needle, and its shadow a little below it on the face.
        Rectangle {
            x: face.cx - width / 2 + look.px(4)
            y: face.cy - height + look.px(6)
            width: look.px(4)
            height: face.r + look.px(14)
            color: Qt.rgba(0, 0, 0, 0.14)
            transformOrigin: Item.Bottom
            rotation: -50 + 100 * needle.value
        }
        Rectangle {
            x: face.cx - width / 2
            y: face.cy - height
            width: look.px(4)
            height: face.r + look.px(14)
            color: "#141414"
            antialiasing: true
            transformOrigin: Item.Bottom
            rotation: -50 + 100 * needle.value
        }

        // The glass over it, catching the room's light.
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.22) }
                GradientStop { position: 0.35; color: Qt.rgba(1, 1, 1, 0) }
            }
        }
    }

    CardCover {
        x: look.px(24)
        y: look.px(310)
        width: look.px(124)
        height: width
        radius: look.px(6)
        art: look.card !== null ? look.card.artwork : ""
        colour: look.base
    }

    Text {
        x: look.px(170)
        y: look.px(398)
        width: look.w - x - look.px(24)
        text: look.card !== null ? (look.card.artist !== "" ? look.card.title + "  ·  " + look.card.artist : look.card.title) : ""
        color: "#a99877"
        elide: Text.ElideRight
        font.pixelSize: Math.round(look.px(22))
    }
}
