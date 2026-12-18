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

    // The trace: three blue strings side by side, drawn the way the Three
    // lines theme draws its line now. A steady wave runs along them, and
    // how high it stands is the sound itself: the bass in the middle and
    // the treble towards the ends, the whole outline blurred and made to
    // fall from the middle outwards, so it is one smooth swell that opens
    // out from the centre rather than crests jumping at random. Each part
    // rises at once and settles slowly, the ends are held still, and at
    // silence the strings lie straight. The outer two follow the middle one
    // a little lower, as echoes of it.
    Item {
        id: trace

        x: look.px(56)
        y: look.px(372)
        width: look.px(470)
        height: look.px(76)

        readonly property int strings: 3
        readonly property int steps: 96
        readonly property real waves: 6
        readonly property real gap: look.px(7)
        readonly property real reach: trace.height / 2 - trace.gap - look.px(4)

        // Points along half of it, middle to end.
        readonly property int points: 24
        property var outline: []
        property real carrier: 0
        property real loudest: 0.2


        // The outline as the bands have it now: middle to end, bass to
        // treble, against the loudest of late, blurred and falling.
        function wanted() {
            const n = trace.points;
            const heard = [];
            let loud = 0;
            for (let i = 0; i < n; ++i) {
                const out = i / (n - 1);
                const v = look.playing ? bands.at(Math.round(out * (bands.count - 1))) : 0;
                heard.push(v);
                loud = Math.max(loud, v);
            }
            trace.loudest = Math.max(loud, trace.loudest, 0.2);
            const sigma = 1.6;
            const shaped = [];
            let falling = 1e9;
            for (let i = 0; i < n; ++i) {
                let sum = 0;
                let weights = 0;
                for (let k = -5; k <= 5; ++k) {
                    const j = i + k;
                    if (j < 0 || j >= n) {
                        continue;
                    }
                    const w = Math.exp(-(k * k) / (2 * sigma * sigma));
                    sum += heard[j] * w;
                    weights += w;
                }
                const blurred = sum / weights / trace.loudest;
                falling = Math.min(falling, blurred);
                const hump = falling * 0.85 + blurred * 0.15;
                const out = i / (n - 1);
                shaped.push(Math.min(1, hump) * (1 - Math.pow(out, 6)));
            }
            shaped[n - 1] = 0;
            return shaped;
        }

        // How high the wave stands at a place along it, from 0 to 1.
        function heightAt(along) {
            const n = trace.outline.length;
            if (n < 2) {
                return 0;
            }
            const out = Math.abs(2 * along - 1) * (n - 1);
            const below = Math.min(Math.floor(out), n - 2);
            let between = out - below;
            between = between * between * (3 - 2 * between);
            return trace.outline[below] * (1 - between) + trace.outline[below + 1] * between;
        }

        // One string's points, the middle one through the middle.
        function path(string) {
            const points = [];
            const middle = trace.height / 2 + (string - 1) * trace.gap;
            const echo = string === 1 ? 1 : 0.72;
            for (let i = 0; i <= trace.steps; ++i) {
                const along = i / trace.steps;
                const wave = Math.cos(2 * Math.PI * trace.waves * (along - 0.5) - trace.carrier);
                points.push(Qt.point(trace.width * along,
                                     middle + trace.reach * echo * trace.heightAt(along) * wave));
            }
            return points;
        }

        readonly property bool still: {
            for (let i = 0; i < trace.outline.length; ++i) {
                if (trace.outline[i] > 0.002) {
                    return false;
                }
            }
            return true;
        }

        FrameAnimation {
            running: look.playing || !trace.still
            onTriggered: {
                const dt = Math.min(0.1, frameTime);
                const want = trace.wanted();
                const was = trace.outline.length === want.length ? trace.outline : want.map(() => 0);
                const next = [];
                for (let i = 0; i < want.length; ++i) {
                    // Up in a few hundredths of a second, down in a third.
                    const rate = want[i] > was[i] ? 1 - Math.exp(-dt * 1000 / 30)
                                                  : 1 - Math.exp(-dt * 1000 / 320);
                    let v = was[i] + (want[i] - was[i]) * rate;
                    if (v < 0.002 && want[i] < 0.002) {
                        v = 0;
                    }
                    next.push(v);
                }
                trace.outline = next;

                // The loudest of late, forgotten over a few seconds.
                trace.loudest = Math.max(0.2, trace.loudest * Math.exp(-dt / 4));
                trace.carrier = (trace.carrier + 2 * Math.PI * 0.25 * dt) % (2 * Math.PI);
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
