import QtQuick
import QtQuick.Shapes

import lw.view

// The scene's own elements: shapes, drawn lines and pictures.
//
// Everything arrives from the model already worked out, including what the
// music has done to it and where the wave along a path has got to. Nothing
// here measures anything or keeps anything: it draws the list it is given,
// at the size of the screen.
//
// Positions and sizes are fractions of the screen, so a scene made on one
// monitor is the same scene on another.
Item {
    id: root

    // The scene from the style model, in the order it is drawn. A model
    // rather than a list: a scene that moves is handed over sixty times a
    // second, and a view given a new list each time throws away everything
    // it has built.
    required property var scene

    // The album art, for whatever draws with it, or an empty URL when there
    // is none.
    required property url artwork

    // A colour taken from that art, fully transparent when there is none,
    // and one taken from the wallpaper the same way.
    required property color accent
    required property color wallpaperColor

    // Where the room the desktop leaves free ends, which is where a taskbar
    // starts. Anything along the bottom is drawn along this.
    required property real floorY

    // Which side of the words this layer is. The list says which side each
    // element belongs on, and the two instances draw one side each.
    required property bool behindTheWords

    // Whether this machine's renderer can run shaders of our own. The
    // software one cannot — it draws with a painter and has no pipeline to
    // put a shader in — and that is what a machine without a usable graphics
    // device falls back to, and what the tests draw with. Everything that
    // has a shader also knows how to draw without one.
    readonly property bool shaders: Renderer.allowed
                                    && GraphicsInfo.api !== GraphicsInfo.Unknown
                                    && GraphicsInfo.api !== GraphicsInfo.Software
                                    && GraphicsInfo.api !== GraphicsInfo.Null

    // The colour, with however far round the wheel the music has turned it.
    // A colour with nothing to turn, such as white or grey, is left alone.
    function shifted(base, amount) {
        if (amount <= 0.001 || base.hslSaturation <= 0.01) {
            return base;
        }

        const hue = (Math.max(0, base.hslHue) + amount) % 1.0;
        return Qt.hsla(hue, base.hslSaturation, base.hslLightness, base.a);
    }

    Repeater {
        model: root.scene

        delegate: Item {
            id: piece

            // The row's whole element, which is the map the model built.
            required property var element

            readonly property var it: piece.element
            readonly property color tint: root.shifted(piece.it.color, piece.it.hueShift)
            readonly property real glow: piece.it.glow

            anchors.fill: parent
            visible: piece.it.enabled && piece.it.behindTheWords === root.behindTheWords
            opacity: piece.it.opacity

            // --- a drawn line ----------------------------------------------

            Shape {
                anchors.fill: parent
                visible: piece.it.type === "path"

                // The glow is the same line drawn wider and fainter under
                // it, which is what a light source looks like from here.
                ShapePath {
                    strokeColor: Qt.rgba(piece.tint.r, piece.tint.g, piece.tint.b,
                                         0.35 * piece.glow)
                    strokeWidth: Math.max(1, piece.it.thickness * root.height * 4)
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin
                    fillColor: "transparent"

                    PathPolyline {
                        path: piece.it.type === "path" && piece.glow > 0.001
                              ? piece.drawn : []
                    }
                }

                ShapePath {
                    strokeColor: piece.tint
                    strokeWidth: Math.max(1, piece.it.thickness * root.height)
                    capStyle: ShapePath.RoundCap
                    joinStyle: ShapePath.RoundJoin

                    fillColor: piece.it.filled
                               ? Qt.rgba(piece.tint.r, piece.tint.g, piece.tint.b, 0.35)
                               : "transparent"

                    PathPolyline {
                        path: piece.it.type === "path" ? piece.drawn : []
                    }
                }
            }

            // The points as the screen has them, closed up if the path is.
            readonly property var drawn: {
                const points = piece.it.drawnPoints;
                if (points === undefined) {
                    return [];
                }

                let made = [];
                for (let index = 0; index < points.length; ++index) {
                    made.push(Qt.point(points[index].x * root.width,
                                       points[index].y * root.height));
                }

                if (piece.it.closed && made.length > 1) {
                    made.push(made[0]);
                }

                return made;
            }

            // --- a circle, a ring or a rectangle ----------------------------

            Rectangle {
                id: body

                visible: piece.it.type === "circle" || piece.it.type === "ring"
                         || piece.it.type === "rectangle"

                width: {
                    if (piece.it.type === "rectangle") {
                        return piece.it.width * root.width;
                    }
                    return piece.it.radius * 2 * root.height;
                }
                height: {
                    if (piece.it.type === "rectangle") {
                        return piece.it.height * root.height;
                    }
                    return piece.it.radius * 2 * root.height;
                }

                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                radius: {
                    if (piece.it.type === "rectangle") {
                        return piece.it.cornerRadius * Math.min(width, height);
                    }
                    return width / 2;
                }

                color: piece.it.type === "ring" ? "transparent" : piece.tint
                border.width: piece.it.type === "ring"
                              ? Math.max(1, piece.it.thickness * root.height) : 0
                border.color: piece.tint
            }

            // The same shape, larger and fainter, which is a glow at the
            // cost of one more rectangle.
            Rectangle {
                visible: body.visible && piece.glow > 0.001
                z: -1

                width: body.width + root.height * 0.03 * piece.glow
                height: body.height + root.height * 0.03 * piece.glow
                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: body.rotation
                transformOrigin: Item.Center
                radius: piece.it.type === "rectangle" ? body.radius : width / 2

                color: Qt.rgba(piece.tint.r, piece.tint.g, piece.tint.b,
                               0.3 * piece.glow)
            }

            // --- strings ----------------------------------------------------

            LyricStrings {
                id: played

                // Every block is built for every element, so each one reads
                // only what its own kind has: a property another kind has
                // not got is undefined, and undefined is a warning a frame.
                readonly property bool here: piece.it.type === "strings"

                visible: played.here

                width: played.here ? piece.it.width * root.width : 0
                height: root.height
                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                strings: played.here ? piece.it.strings : []
                waves: played.here ? piece.it.waves : 10

                // Every way of colouring a set ends up as one colour per
                // string, worked out here because this is where the album
                // art and the wallpaper are known.
                colours: {
                    if (!played.here) {
                        return [];
                    }

                    const mode = piece.it.colorMode;
                    const count = piece.it.strings.length;

                    // A soft set of its own, for somebody who wants three
                    // colours that sit together without picking them.
                    const palette = ["#9fc6d8", "#c3b6e4", "#a9dcc6",
                                     "#e3bfc6", "#bcd5a8", "#d8c9a0"];

                    const colours = [];
                    for (let index = 0; index < count; ++index) {
                        let base = piece.tint;

                        if (mode === "white") {
                            base = Qt.rgba(1, 1, 1, 1);
                        } else if (mode === "palette") {
                            base = root.shifted(Qt.color(palette[index % palette.length]),
                                                piece.it.hueShift);
                        } else if (mode === "album") {
                            base = root.accent.a > 0
                                   ? root.shifted(root.accent, piece.it.hueShift) : piece.tint;
                        } else if (mode === "wallpaper") {
                            base = root.wallpaperColor.a > 0
                                   ? root.shifted(root.wallpaperColor, piece.it.hueShift)
                                   : piece.tint;
                        }

                        // A colour each: a little way round the wheel
                        // either side of whatever the mode decided.
                        if (piece.it.perString === true && count > 1 && mode !== "palette") {
                            const place = index / (count - 1) - 0.5;
                            base = root.shifted(base, (place * 0.14 + 1) % 1);
                        }

                        colours.push(base);
                    }

                    return colours;
                }

                colorTo: played.here
                         ? root.shifted(piece.it.colorTo, piece.it.hueShift) : "#ffffff"
                gradient: played.here && piece.it.colorMode === "gradient"
                gap: played.here ? piece.it.gap : 0
                thicknessPx: played.here ? piece.it.thicknessPx : 1
                glowWidthPx: played.here ? piece.it.glowWidthPx : 0
                glow: piece.glow
                screenHeight: root.height
            }

            // --- a row of bars ----------------------------------------------

            SpectrumBars {
                id: meter

                readonly property bool here: piece.it.type === "spectrum"

                visible: meter.here

                // Across the screen, less whatever margin is asked for, and
                // standing on the floor rather than on the bottom of the
                // screen: a taskbar is not somewhere to draw.
                width: meter.here
                       ? Math.max(0, root.width * (1 - 2 * piece.it.sideMargin)) : 0
                height: meter.here ? piece.it.height * root.height : 0

                x: piece.it.x * root.width - width / 2
                y: Math.min(root.floorY, piece.it.y * root.height) - height

                levels: meter.here ? piece.it.levels : []
                peaks: meter.here ? piece.it.peakAt : []
                peaksShown: meter.here && piece.it.peaks === true

                barStyle: meter.here ? piece.it.barStyle : "soft"
                gapRatio: meter.here ? piece.it.gapRatio : 0.3
                reflection: meter.here ? piece.it.reflection : 0
                glow: meter.here ? piece.glow : 0

                // White, the colour it was given, or one borrowed from the
                // wallpaper or the album art; a gradient runs from that to
                // the second colour. A borrowed colour that is not there
                // falls back to the one the document holds.
                color: {
                    if (!meter.here) {
                        return "#ffffff";
                    }

                    const mode = piece.it.colorMode;
                    if (mode === "white") {
                        return "#ffffff";
                    }
                    if (mode === "album") {
                        return root.accent.a > 0 ? root.accent : piece.tint;
                    }
                    if (mode === "wallpaper") {
                        return root.wallpaperColor.a > 0 ? root.wallpaperColor : piece.tint;
                    }

                    return piece.tint;
                }

                colorTo: meter.here && piece.it.colorMode === "gradient"
                         ? piece.it.colorTo : meter.color

            }

            // --- ink ---------------------------------------------------------

            // Filaments carried about by a field that curls, leaving
            // strands behind them on a sheet that is only ever washed a
            // little. All of it happens on the graphics card and stays
            // there; where the card cannot keep a float texture, the still
            // sheet underneath is what is drawn instead.
            Item {
                id: drop

                objectName: "inkSheet"

                readonly property bool here: piece.it.type === "ink"

                visible: drop.here
                width: drop.here ? piece.it.width * root.width : 0
                height: drop.here ? piece.it.height * root.height : 0

                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                // Light strands added to the wallpaper, or dark ones laid
                // over it. Neither puts anything behind them: what the
                // user chose to look at is still what they see between the
                // strokes.
                readonly property bool added: drop.here && piece.it.paperMode !== "dark"

                // A soft set of its own, for somebody who wants a colour
                // that sits with the wallpaper without picking one.
                readonly property var palette: drop.added
                                               ? ["#eaf2ff", "#ffe8d6", "#dcffe8", "#f6ddff"]
                                               : ["#1b1b22", "#2b2340", "#1d3330", "#3a2224"]

                readonly property color tint: {
                    if (!drop.here) {
                        return "#ffffff";
                    }

                    const mode = piece.it.colorMode;
                    if (mode === "palette") {
                        return root.shifted(Qt.color(drop.palette[0]), piece.it.hueShift);
                    }
                    if (mode === "album") {
                        return root.accent.a > 0
                               ? root.shifted(root.accent, piece.it.hueShift) : piece.tint;
                    }
                    if (mode === "wallpaper") {
                        return root.wallpaperColor.a > 0
                               ? root.shifted(root.wallpaperColor, piece.it.hueShift)
                               : piece.tint;
                    }

                    return piece.tint;
                }

                readonly property color tintTo: {
                    if (!drop.here) {
                        return "#ffffff";
                    }

                    if (piece.it.colorMode === "palette") {
                        return root.shifted(Qt.color(drop.palette[1]), piece.it.hueShift);
                    }

                    return root.shifted(piece.it.colorTo, piece.it.hueShift);
                }

                QuietInk {
                    anchors.fill: parent
                    visible: drop.here && !flow.drawable

                    color: drop.tint
                    colorTo: drop.tintTo
                    gradient: drop.here && (piece.it.colorMode === "gradient"
                                            || piece.it.colorMode === "palette")

                    strength: drop.here ? Math.min(1.0, piece.it.strength * 2.6) : 0
                }

                FlowingInk {
                    id: flow

                    anchors.fill: parent
                    visible: drop.here && flow.drawable

                    count: drop.here ? piece.it.filaments : 0
                    trailLength: drop.here ? Math.round(piece.it.trailLength) : 48

                    strength: drop.here ? piece.it.strength : 0
                    lineWidth: drop.here ? piece.it.lineWidth : 0.0011

                    taper: drop.here ? piece.it.taper : 0.85
                    fallOff: drop.here ? piece.it.coreGlow : 1.1
                    depth: drop.here ? piece.it.depth : 0

                    emission: drop.here ? piece.it.emission : 0.5
                    coherence: drop.here ? piece.it.coherence : 0.98
                    noiseScale: drop.here ? piece.it.noiseScale : 16
                    life: drop.here ? piece.it.life : 2.2

                    settle: drop.here ? piece.it.settle : 1
                    clusterBreath: drop.here ? piece.it.clusterBreath : 0

                    added: drop.added

                    burst: drop.here ? piece.it.burst : 0
                    pulse: drop.here ? piece.it.pulse : 0

                    squeeze: drop.here ? piece.it.coreSqueeze : 0
                    stretch: drop.here ? piece.it.coreStretch : 0

                    // Held sound draws the ink home; struck sound lets it
                    // run. A quiet passage is the ink collecting rather
                    // than the ink carrying on more quietly.
                    gather: drop.here ? (1 - piece.it.character) * (1 - piece.it.buildUp) : 0
                    brightness: drop.here ? piece.it.brightness : 1
                    flow: drop.here ? piece.it.flow : 0
                    turbulence: drop.here ? piece.it.turbulence : 0
                    detail: drop.here ? piece.it.detail : 0
                    travelled: drop.here ? piece.it.travelled : 0
                    core: drop.here ? piece.it.core : Qt.point(0, 0)

                    color: drop.tint
                    colorTo: drop.tintTo
                    gradient: drop.here && (piece.it.colorMode === "gradient"
                                            || piece.it.colorMode === "palette")
                }

                // The beat meter, which is off unless somebody turned it
                // on to measure something. Three bars for the bands, a
                // square that lights on a beat, and a row of marks that
                // walks across as the frames go by so a delay between a
                // beat and the ink answering it can be counted rather
                // than argued about.
                InkBeatMeter {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.margins: 12

                    visible: drop.here && piece.it.debugOverlay === true

                    bass: drop.here ? piece.it.low : 0
                    mid: drop.here ? piece.it.middle : 0
                    treble: drop.here ? piece.it.high : 0

                    beat: drop.here ? piece.it.pulse : 0
                    burst: drop.here ? piece.it.burst : 0

                    intensity: drop.here ? piece.it.intensity : 0
                    character: drop.here ? piece.it.character : 0
                    buildUp: drop.here ? piece.it.buildUp : 0
                    drop: drop.here ? piece.it.drop : 0
                    silent: drop.here ? piece.it.silent === true : true
                }
            }

            // --- a ring of smoke --------------------------------------------

            // Thousands of soft points of light added together, laid out
            // once round a circle and displaced by noise every frame. It
            // needs a renderer that can run a shader of ours; where there is
            // none, the quiet ring underneath is what is drawn instead.
            Item {
                id: smoke

                objectName: "particleRing"

                readonly property bool here: piece.it.type === "particles"

                // The item holds the ring and the room its smoke needs, so
                // nothing is cut off at the edge when a beat opens it out.
                readonly property real reach: smoke.here
                                              ? (piece.it.radius + piece.it.band * 2.4) * 2.2 : 0

                visible: smoke.here
                width: smoke.reach * root.height
                height: smoke.reach * root.height

                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                // Every way of colouring it ends up as one colour, worked
                // out here because this is where the album art and the
                // wallpaper are known.
                readonly property color tint: {
                    if (!smoke.here) {
                        return "#ffffff";
                    }

                    const mode = piece.it.colorMode;
                    if (mode === "white") {
                        return Qt.rgba(1, 1, 1, 1);
                    }
                    if (mode === "album") {
                        return root.accent.a > 0
                               ? root.shifted(root.accent, piece.it.hueShift) : piece.tint;
                    }
                    if (mode === "wallpaper") {
                        return root.wallpaperColor.a > 0
                               ? root.shifted(root.wallpaperColor, piece.it.hueShift)
                               : piece.tint;
                    }

                    return piece.tint;
                }

                // How far the ring sits out and how wide its band is, as
                // shares of the item rather than of the screen, because the
                // item is the ring plus the room its smoke needs.
                readonly property real ringRadius: smoke.reach > 0
                                                   ? piece.it.radius / smoke.reach : 0
                readonly property real ringBand: smoke.reach > 0
                                                 ? piece.it.band / smoke.reach : 0

                QuietRing {
                    anchors.fill: parent
                    visible: smoke.here && !ring.drawable

                    radius: smoke.ringRadius
                    band: smoke.ringBand

                    color: smoke.tint
                    colorTo: smoke.here ? root.shifted(piece.it.colorTo, piece.it.hueShift)
                                        : "#ffffff"
                    gradient: smoke.here && piece.it.colorMode === "gradient"

                    // Brighter than one particle is, because it is the whole
                    // band at once rather than thousands of them added up.
                    brightness: smoke.here ? Math.min(1.0, piece.it.brightness * 6.0) : 0
                }

                SmokeRing {
                    id: ring

                    anchors.fill: parent
                    visible: smoke.here && ring.drawable

                    count: smoke.here ? piece.it.particles : 0

                    radius: smoke.ringRadius
                    band: smoke.ringBand

                    swell: smoke.here ? piece.it.swell : 0
                    spread: smoke.here ? piece.it.spreadNow : 0
                    drift: smoke.here ? piece.it.drift : 0

                    wander: smoke.here ? piece.it.wander : 0
                    grain: smoke.here ? piece.it.grainPx : 2
                    brightness: smoke.here ? piece.it.brightness : 0

                    color: smoke.tint
                    colorTo: smoke.here ? root.shifted(piece.it.colorTo, piece.it.hueShift)
                                        : "#ffffff"
                    gradient: smoke.here && piece.it.colorMode === "gradient"
                }
            }

            // --- a record ---------------------------------------------------

            // A sleeve with the record half out of it: the cover square on
            // one side, the disc turning where it has been pulled clear,
            // and a shadow between them so that one is plainly in front of
            // the other. It is one composition rather than a disc on its
            // own, which is what gives a flat desktop some depth.
            Item {
                id: turntable

                // Named so that a test can measure the whole composition
                // rather than the disc, which is only part of it.
                objectName: "recordComposition"

                readonly property bool here: piece.it.type === "record"

                // The sleeve is square and as tall as the whole thing: the
                // size setting is how big the cover is, so that changing
                // how far the record slides out does not resize the cover.
                readonly property real sleeveSide: turntable.here ? piece.it.size * root.height : 0
                readonly property real slide: turntable.here
                                              ? piece.it.slideOut * turntable.sleeveSide : 0
                readonly property bool toLeft: turntable.here
                                               && piece.it.slideSide === "left"

                readonly property real shadow: turntable.here ? piece.it.shadow : 0

                // A record is a little smaller than the card it came in.
                readonly property real discSide: turntable.sleeveSide * 0.94

                visible: turntable.here
                width: turntable.sleeveSide + turntable.slide
                height: turntable.sleeveSide

                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                // --- the record, behind the sleeve ---

                Item {
                    id: holder

                    width: turntable.discSide
                    height: turntable.discSide

                    x: (turntable.toLeft ? 0 : turntable.slide)
                       + (turntable.sleeveSide - turntable.discSide) / 2
                    y: (turntable.sleeveSide - turntable.discSide) / 2

                    SoftShadow {
                        anchors.fill: parent

                        strength: turntable.shadow
                        corner: 0.5
                        spread: 0.06
                        drop: 0.03
                    }

                    VinylRecord {
                        id: disc

                        anchors.fill: parent

                        // The only thing that turns. Everything drawn over
                        // it stays where it is, which is what makes it read
                        // as a record under a light rather than a picture
                        // being spun.
                        rotation: turntable.here ? piece.it.angle : 0
                        transformOrigin: Item.Center

                        discColor: piece.tint
                        labelColor: turntable.here ? piece.it.labelColor : "transparent"

                        // The album art goes on the label, which the record
                        // paints: a picture cut to a circle needs a shader,
                        // and this has to be drawn on machines that have
                        // none.
                        artwork: turntable.here ? root.artwork : ""
                    }

                    // The light across it, which does not turn. Two soft
                    // bands rather than a highlight: a record picks up
                    // whatever is above it in two long reflections.
                    //
                    // Worked out for each pixel where the renderer can run
                    // a shader of ours, because a handful of gradient stops
                    // leaves bands with edges where the stops are.
                    ShaderEffect {
                        anchors.fill: parent
                        visible: root.shaders

                        fragmentShader: root.shaders ? "qrc:/lw/view/sheen.frag.qsb" : ""

                        property real strength: 0.34
                        property real angle: 0.9
                    }

                    Shape {
                        anchors.fill: parent
                        visible: !root.shaders
                        preferredRendererType: Shape.CurveRenderer
                        opacity: 0.5

                        ShapePath {
                            strokeWidth: -1
                            fillGradient: LinearGradient {
                                x1: 0
                                y1: 0
                                x2: holder.width
                                y2: holder.height

                                GradientStop { position: 0.0; color: "#00ffffff" }
                                GradientStop { position: 0.30; color: "#2effffff" }
                                GradientStop { position: 0.44; color: "#06ffffff" }
                                GradientStop { position: 0.62; color: "#1cffffff" }
                                GradientStop { position: 0.80; color: "#04ffffff" }
                                GradientStop { position: 1.0; color: "#00ffffff" }
                            }

                            PathAngleArc {
                                centerX: holder.width / 2
                                centerY: holder.height / 2
                                radiusX: holder.width / 2
                                radiusY: holder.height / 2
                                startAngle: 0
                                sweepAngle: 360
                            }
                        }
                    }
                }

                // --- the sleeve, in front of it ---

                Item {
                    id: sleeve

                    objectName: "recordSleeve"

                    width: turntable.sleeveSide
                    height: turntable.sleeveSide

                    x: turntable.toLeft ? turntable.slide : 0
                    y: 0

                    // Thrown onto the record behind it as much as onto the
                    // desktop, which is the whole reason the record reads
                    // as being behind rather than beside.
                    SoftShadow {
                        anchors.fill: parent

                        strength: turntable.shadow
                        corner: 0.012
                        spread: 0.09
                        drop: 0.045
                    }

                    Rectangle {
                        id: card

                        anchors.fill: parent
                        clip: true

                        radius: width * 0.012
                        color: turntable.here ? piece.it.sleeveColor : "transparent"

                        // The cover, where there is one. Where there is
                        // not, the card is left plain rather than filled
                        // with something invented.
                        Image {
                            anchors.fill: parent

                            source: turntable.here ? root.artwork : ""
                            visible: source.toString() !== ""

                            fillMode: Image.PreserveAspectCrop
                            asynchronous: true
                            smooth: true
                        }

                        // The mouth the record came out of: a shadow down
                        // the inside of that edge, so the card reads as
                        // something open rather than something printed.
                        Rectangle {
                            width: parent.width * 0.09
                            height: parent.height

                            x: turntable.toLeft ? 0 : parent.width - width

                            gradient: Gradient {
                                orientation: Gradient.Horizontal

                                GradientStop {
                                    position: 0.0
                                    color: turntable.toLeft ? "#59000000" : "#00000000"
                                }
                                GradientStop {
                                    position: 1.0
                                    color: turntable.toLeft ? "#00000000" : "#59000000"
                                }
                            }
                        }

                        // A hair of light along the top edge, which is what
                        // gives a piece of card its thickness.
                        Rectangle {
                            width: parent.width
                            height: Math.max(1, parent.width * 0.005)

                            color: Qt.rgba(1, 1, 1, 0.12)
                        }
                    }

                    Rectangle {
                        anchors.fill: parent

                        color: "transparent"
                        radius: card.radius

                        border.width: 1
                        border.color: Qt.rgba(1, 1, 1, 0.09)
                    }
                }

                // The needle, which rests further in the longer the record
                // has been playing. Off unless somebody asks for it.
                Item {
                    visible: turntable.here && piece.it.showTonearm === true

                    width: holder.width
                    height: holder.height
                    x: holder.x
                    y: holder.y

                    Rectangle {
                        id: pivot

                        x: parent.width * 0.96
                        y: parent.height * 0.08
                        width: parent.width * 0.07
                        height: width
                        radius: width / 2

                        color: Qt.rgba(1, 1, 1, 0.22)
                    }

                    Rectangle {
                        width: parent.width * 0.52
                        height: Math.max(2, parent.width * 0.012)
                        radius: height / 2

                        x: pivot.x + pivot.width / 2 - width
                        y: pivot.y + pivot.height / 2 - height / 2

                        // Swung in while it is playing and lifted off again
                        // when it stops, which is the one thing the needle
                        // has to do.
                        rotation: turntable.here ? 28 - 10 * piece.it.spin : 28
                        transformOrigin: Item.Right

                        color: Qt.rgba(1, 1, 1, 0.3)
                    }
                }
            }

            // --- a picture --------------------------------------------------

            Image {
                visible: piece.it.type === "image" && source.toString() !== ""

                width: piece.it.width * root.width
                height: piece.it.height * root.height
                x: piece.it.x * root.width - width / 2
                y: piece.it.y * root.height - height / 2

                rotation: piece.it.rotation
                transformOrigin: Item.Center

                source: piece.it.type === "image" && piece.it.source !== ""
                        ? "file:///" + piece.it.source : ""
                fillMode: Image.PreserveAspectFit
                asynchronous: true
                smooth: true
            }
        }
    }
}
