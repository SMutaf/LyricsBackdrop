import QtQuick
import QtQuick.Shapes

// Cyberpunk, as a neon sign seen through a rainy window at night: the song's
// name in pink neon tube, the singer in blue, the cover lit up beside them
// like a screen on a wall, with scanlines and a pink glow, a blue trace that
// shakes with the sound, and the words under it all.
//
// Drawn on a plate of 1040 by 680 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 1040

    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property color pink: look.card !== null ? look.card.keyed("#ff3cb4", false) : "#ff3cb4"
    readonly property color blue: "#22e4ff"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    CardBands {
        id: bands
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
        count: 16
    }

    Rectangle {
        anchors.fill: parent
        color: "#07060d"
    }

    // Rain on the glass: fine streaks, a little slanted.
    Item {
        anchors.fill: parent
        clip: true

        Repeater {
            model: 44

            Rectangle {
                required property int index
                readonly property real r: Math.abs(Math.sin(index * 12.9898) * 43758.5453) % 1

                x: look.w * ((index + r) / 44)
                y: -look.h * 0.1 + look.h * r * 0.4
                width: Math.max(1, look.px(1.5))
                height: look.h * (0.35 + r * 0.6)
                rotation: 10
                color: Qt.rgba(0.63, 0.78, 1.0, 0.05 + r * 0.05)
            }
        }
    }

    // --- the screen ------------------------------------------------------------

    // Its glow on the wall round it: rings of light, fainter outwards.
    Repeater {
        model: 6

        Rectangle {
            required property int index

            x: look.px(576 - 6 - index * 6)
            y: look.px(44 - 6 - index * 6)
            width: look.px(412 + index * 12)
            height: width
            radius: look.px(12 + index * 6)
            color: "transparent"
            border.width: look.px(7)
            border.color: look.pink
            opacity: 0.22 - index * 0.032
        }
    }

    Item {
        x: look.px(576)
        y: look.px(44)
        width: look.px(400)
        height: width

        CardCover {
            anchors.fill: parent
            radius: look.px(6)
            detail: 2
            art: look.card !== null ? look.card.artwork : ""
            colour: look.card !== null ? look.card.base : "#333"
        }
        Repeater {
            model: Math.floor(parent.height / look.px(6))

            Rectangle {
                required property int index

                y: index * look.px(6)
                width: parent.width
                height: Math.max(1, look.px(2.5))
                color: "#000000"
                opacity: 0.3
            }
        }
    }

    // --- the neon --------------------------------------------------------------

    // A word in neon tube: the tube itself, and round it its light, drawn
    // as copies of the word in the tube's colour, spread a little each way
    // and faint, the nearer ones stronger.
    component Neon: Item {
        id: neon

        property string text
        property color tube: "#ffffff"
        property color light: "#ff3cb4"
        property string family
        property int weight: Font.Normal
        property real size: 40
        property real spacing: 0
        property int lines: 1
        property real reach: 6

        Repeater {
            model: [[1, 0, 0.16], [-1, 0, 0.16], [0, 1, 0.16], [0, -1, 0.16],
                    [0.7, 0.7, 0.12], [-0.7, 0.7, 0.12], [0.7, -0.7, 0.12], [-0.7, -0.7, 0.12],
                    [2, 0, 0.07], [-2, 0, 0.07], [0, 2, 0.07], [0, -2, 0.07]]

            Text {
                required property var modelData

                x: modelData[0] * neon.reach
                y: modelData[1] * neon.reach
                width: neon.width
                height: neon.height
                opacity: modelData[2] * 2.2
                text: neon.text
                color: neon.light
                wrapMode: Text.WordWrap
                maximumLineCount: neon.lines
                elide: Text.ElideRight
                fontSizeMode: neon.lines > 1 ? Text.Fit : Text.FixedSize
                minimumPixelSize: Math.round(neon.size * 0.3)
                verticalAlignment: Text.AlignTop
                font.family: neon.family
                font.weight: neon.weight
                font.pixelSize: Math.round(neon.size)
                font.letterSpacing: neon.spacing
            }
        }
        Text {
            width: neon.width
            height: neon.height
            text: neon.text
            color: neon.tube
            wrapMode: Text.WordWrap
            maximumLineCount: neon.lines
            elide: Text.ElideRight
            fontSizeMode: neon.lines > 1 ? Text.Fit : Text.FixedSize
            minimumPixelSize: Math.round(neon.size * 0.3)
            verticalAlignment: Text.AlignTop
            font.family: neon.family
            font.weight: neon.weight
            font.pixelSize: Math.round(neon.size)
            font.letterSpacing: neon.spacing
        }
    }

    Neon {
        x: look.px(52)
        y: look.px(50)
        width: look.px(490)
        height: look.px(250)
        text: look.card !== null ? look.card.title.toLocaleUpperCase() : ""
        tube: "#ffe6f6"
        light: look.pink
        family: "Monoton"
        size: look.px(92)
        lines: 3
        reach: look.px(3)
    }
    Neon {
        x: look.px(56)
        y: look.px(318)
        width: look.px(490)
        height: look.px(44)
        text: look.card !== null ? look.card.artist.toLocaleUpperCase() : ""
        tube: "#bff6ff"
        light: look.blue
        family: "Oswald"
        weight: Font.DemiBold
        size: look.px(30)
        spacing: look.px(10)
        reach: look.px(2.5)
    }

    // The trace: three blue strings side by side, one wave drawn three
    // times, moving the way the strings of the strings scene do. Two waves of
    // nearly the same length added together, so they beat into swells with
    // quiet places between them, running slowly in opposite directions, and
    // held still at both ends. How far they swing is how loud the guitar's
    // part of the sound is, reached quickly and let go of slowly, so at
    // silence they lie straight.
    Item {
        id: trace

        x: look.px(56)
        y: look.px(372)
        width: look.px(470)
        height: look.px(76)

        readonly property int strings: 3
        readonly property int steps: 72
        readonly property real waves: 3.2
        readonly property real gap: look.px(7)
        readonly property real reach: trace.height / 2 - trace.gap - look.px(4)

        property real phaseOne: 0
        property real phaseTwo: 0
        property real level: 0

        // The middle of the guitar's part of the spectrum.
        readonly property real heard: (bands.at(5) + bands.at(6) + bands.at(7)
                                       + bands.at(8) + bands.at(9) + bands.at(10)) / 6

        // One string's points, the middle one through the middle.
        function path(string) {
            const points = [];
            const middle = trace.height / 2 + (string - 1) * trace.gap;
            const swing = trace.reach * Math.min(1, trace.level * 1.6);
            for (let i = 0; i <= trace.steps; ++i) {
                const along = i / trace.steps;
                const held = Math.pow(Math.sin(Math.PI * along), 1.6);
                const first = Math.sin(2 * Math.PI * trace.waves * along + trace.phaseOne);
                const second = Math.sin(2 * Math.PI * trace.waves * 1.12 * along + trace.phaseTwo);
                points.push(Qt.point(trace.width * along, middle + swing * held * (first + second) / 2));
            }
            return points;
        }

        FrameAnimation {
            running: look.playing || trace.level > 0.002
            onTriggered: {
                const dt = Math.min(0.1, frameTime);
                const turn = 2 * Math.PI * 0.11 * dt;
                trace.phaseOne += turn;
                trace.phaseTwo -= turn;
                const want = look.playing ? trace.heard : 0;
                // Up in about a tenth of a second, down in about half.
                const rate = want > trace.level ? 1 - Math.exp(-dt * 1000 / 90)
                                                : 1 - Math.exp(-dt * 1000 / 460);
                trace.level += (want - trace.level) * rate;
            }
        }

        Repeater {
            model: trace.strings

            Shape {
                id: string

                required property int index
                readonly property var points: trace.path(string.index)

                anchors.fill: parent
                preferredRendererType: Shape.CurveRenderer

                // Its light, wide and faint, then the string itself.
                ShapePath {
                    strokeWidth: look.px(12)
                    strokeColor: Qt.rgba(look.blue.r, look.blue.g, look.blue.b, 0.12)
                    fillColor: "transparent"
                    joinStyle: ShapePath.RoundJoin
                    capStyle: ShapePath.RoundCap

                    PathPolyline { path: string.points }
                }
                ShapePath {
                    strokeWidth: look.px(2.4)
                    strokeColor: look.blue
                    fillColor: "transparent"
                    joinStyle: ShapePath.RoundJoin
                    capStyle: ShapePath.RoundCap

                    PathPolyline { path: string.points }
                }
            }
        }
    }
}
