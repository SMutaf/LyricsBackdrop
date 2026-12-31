import QtQuick
import QtQuick.Shapes

import lw.view

// The scene's own elements: a row of bars, the ink, the heart, the fish, the
// shaders.
//
// Everything arrives from the model already worked out, including what the
// music has done to it. Nothing here measures anything or keeps anything: it
// draws the list it is given, at the size of the screen.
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

    // What is drawn under the scene -- the wallpaper and the colour behind
    // it -- for whatever takes its colour from what is under it. Nothing
    // where there is no wallpaper to read, such as a card in the editor.
    property Item ground: null

    // Where the room the desktop leaves free ends, which is where a taskbar
    // starts. Anything along the bottom is drawn along this.
    required property real floorY

    // Which side of the words this layer is. The list says which side each
    // element belongs on, and the two instances draw one side each.
    required property bool behindTheWords

    // How far through the song it is, from nothing to one, for an element
    // that shows it, asked for with each picture it draws; and how light the
    // wallpaper is, from black to white, for one drawn differently over a
    // light one. Nothing and black where nobody said.
    property var songPlayed: null
    property real wallLight: 0

    // The wallpaper itself and the colour behind it, for what is seen
    // through or mirrors it.
    property url wallpaperUrl: ""

    // In a picture of another shape than the screen, a thing that stands
    // near a side is kept whole and inside it.
    property bool keptInside: false

    property color desktopColor: "transparent"

    // How finely the heavy things -- the shaders and the ink -- are worked
    // out, as a share of the pixels they cover. One on the desktop; the
    // preview, which shows the screen a quarter the size, asks for about
    // that much and has them drawn small and stretched, while the words
    // over them stay sharp.
    property real drawScale: 1.0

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
            // Not every kind has a colour or a glow of its own.
            readonly property color tint: root.shifted(piece.it.color !== undefined ? piece.it.color : "#ffffff",
                                                       piece.it.hueShift || 0)
            readonly property real glow: piece.it.glow || 0

            anchors.fill: parent
            visible: piece.it.enabled && piece.it.behindTheWords === root.behindTheWords
            opacity: piece.it.opacity

            // --- a row of bars ----------------------------------------------

            SpectrumBars {
                id: meter

                readonly property bool here: piece.it.type === "spectrum"

                // Drawn as light, in one of the four looks, unless the
                // plain bars are asked for.
                readonly property bool light: meter.here && piece.it.look !== "bars"

                // Or as coloured glass, which takes a shader; without one it
                // is drawn as light.
                readonly property bool glass: meter.here && piece.it.look === "glass" && root.shaders

                visible: meter.here && !meter.light

                // Across the screen, less whatever margin is asked for, and
                // standing on the floor rather than on the bottom of the
                // screen: a taskbar is not somewhere to draw.
                width: meter.here
                       ? Math.max(0, root.width * (1 - 2 * piece.it.sideMargin)) : 0
                height: meter.here ? piece.it.height * root.height : 0

                x: piece.it.x * root.width - width / 2
                y: Math.min(root.floorY, piece.it.y * root.height) - height

                levels: meter.here && !meter.light ? piece.it.levels : []
                peaks: meter.here && !meter.light ? piece.it.peakAt : []
                // Marks over the bars only in the looks drawn as light: over
                // the plain bars they read as stray lines.
                peaksShown: meter.here && meter.light && piece.it.peaks === true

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
                        return root.accent.a > 0
                               ? root.shifted(root.accent, piece.it.hueShift) : piece.tint;
                    }
                    if (mode === "wallpaper") {
                        return root.wallpaperColor.a > 0
                               ? root.shifted(root.wallpaperColor, piece.it.hueShift) : piece.tint;
                    }

                    return piece.tint;
                }

                colorTo: meter.here && piece.it.colorMode === "gradient"
                         ? root.shifted(piece.it.colorTo, piece.it.hueShift) : meter.color

            }

            // The same row drawn as light, which is how it looks unless the
            // plain bars are asked for: neon, lamps, a wave or a curtain.
            // --- a spectrum device ---------------------------------------

            // A small desktop device: knobs and a board of lamps lit by a
            // row of bars, standing by its middle where it is put, as tall
            // as its size asks. It is nearly three times as wide as it is
            // tall, so on a display squarer than most its size goes by the
            // width: it takes the share of it that it takes on the others,
            // and does not run off the side.
            SpectrumDevice {
                objectName: "spectrumDevice"

                readonly property bool here: piece.it.type === "spectrumDevice"

                visible: here
                readonly property real atX: here ? piece.it.x * root.width - width / 2 : 0
                readonly property real edge: root.width * 0.04

                height: !here ? 0
                        : root.keptInside ? Math.min(piece.it.size * root.height, (root.width - edge * 2) / 2.8)
                        : piece.it.size * Math.min(root.height, root.width * 9 / 16)
                width: implicitWidth
                x: root.keptInside ? Math.max(edge, Math.min(root.width - edge - width, atX)) : atX
                y: here ? piece.it.y * root.height - height / 2 : 0
                rotation: here ? piece.it.rotation || 0 : 0

                levels: here ? piece.it.levels : []
                peaks: here ? piece.it.peakAt : []
                peaksShown: here && piece.it.peaks === true
                color: here ? piece.tint : "#ffd23f"
                colorTo: here ? root.shifted(piece.it.colorTo, piece.it.hueShift) : "#c06bff"
                wallpaper: root.wallpaperColor
            }

            SpectrumLight {
                visible: meter.here && meter.light && !meter.glass

                x: meter.x
                y: meter.y
                width: meter.width
                height: meter.height

                look: meter.here && piece.it.look !== undefined ? piece.it.look : "neon"
                levels: visible ? piece.it.levels : []
                peaks: visible ? piece.it.peakAt : []
                peaksShown: meter.peaksShown
                gapRatio: meter.gapRatio
                reflection: meter.reflection
                glow: meter.glow
                color: meter.color
                colorTo: meter.colorTo
            }

            SpectrumGlass {
                visible: meter.glass

                x: meter.x
                y: meter.y
                width: meter.width
                height: meter.height

                levels: visible ? piece.it.levels : []
                drums: visible && piece.it.drums !== undefined ? piece.it.drums : Qt.vector4d(0, 10, 0, 0)
                gapRatio: meter.gapRatio
                glow: meter.glow
                color: meter.color
                colorTo: meter.colorTo
                wallLight: root.wallLight
                screenHeight: root.height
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

                rotation: piece.it.rotation || 0
                transformOrigin: Item.Center

                // Light strands added to the wallpaper, or dark ones laid
                // over it. Neither puts anything behind them: what the
                // user chose to look at is still what they see between the
                // strokes.
                readonly property bool added: drop.here && piece.it.paperMode === "light"

                // Or ink that takes its colour from the wallpaper under it.
                readonly property bool fromGround: drop.here && piece.it.paperMode === "auto"

                // Light over dark and dark over light. Where there is no
                // wallpaper to read the plain light ink is used, which is
                // what an empty desktop needs.
                readonly property color overDark: "#dfe5ef"
                readonly property color overLight: "#121318"

                // Whether it can read the ground pixel by pixel. Where it
                // cannot -- no wallpaper to read, or no shaders to read it
                // with -- it picks one of the two for the whole sheet from
                // the wallpaper's own colour.
                readonly property bool readsGround: drop.fromGround && root.ground !== null
                                                    && root.shaders
                readonly property color guessed: root.wallpaperColor.a > 0
                                                 && root.wallpaperColor.hslLightness > 0.55
                                                 ? drop.overLight : drop.overDark

                // Or a sheet of paper of its own, which is the one way of
                // the three that hides the wallpaper: dark ink on a warm
                // off-white, the way ink is seen in water against a white
                // ground. Not pure white, which on a whole screen glares.
                readonly property bool onPaper: drop.here && piece.it.paperMode === "paper"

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

                Rectangle {
                    anchors.fill: parent
                    visible: drop.onPaper
                    color: "#f1efea"
                    opacity: drop.here ? piece.it.opacity : 0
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
                    fixedColorBufferWidth: root.drawScale < 0.999 && drop.here
                                           ? Math.max(1, Math.round(flow.width * root.drawScale)) : 0
                    fixedColorBufferHeight: root.drawScale < 0.999 && drop.here
                                            ? Math.max(1, Math.round(flow.height * root.drawScale)) : 0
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

                    secondary: drop.here ? piece.it.secondary : 0
                    secondaryCount: drop.here ? piece.it.secondaryCount : 0
                    secondaryEpoch: drop.here ? piece.it.secondaryEpoch : 0
                    // Always the bare filaments, resting on their two
                    // strands. The drop and the heart are still in the item
                    // but no longer offered: the heart is a layer of its
                    // own, and a style saved with either is drawn as
                    // filaments rather than as something the form no longer
                    // shows a way out of.
                    heart: false
                    veiled: false
                    brightness: drop.here ? piece.it.brightness : 1
                    flow: drop.here ? piece.it.flow : 0
                    turbulence: drop.here ? piece.it.turbulence : 0
                    detail: drop.here ? piece.it.detail : 0
                    travelled: drop.here ? piece.it.travelled : 0
                    core: drop.here ? piece.it.core : Qt.point(0, 0)

                    // Taking its colour from the ground, it is drawn white
                    // and laid over, so what reaches the effect below is
                    // only how much ink there is at each place.
                    color: drop.readsGround ? "#ffffff" : (drop.fromGround ? drop.guessed : drop.tint)
                    colorTo: drop.readsGround ? "#ffffff"
                                              : (drop.fromGround ? drop.guessed : drop.tintTo)
                    gradient: drop.here && !drop.fromGround
                              && (piece.it.colorMode === "gradient"
                                  || piece.it.colorMode === "palette")

                    layer.enabled: drop.readsGround
                    layer.effect: ShaderEffect {
                        readonly property color light: drop.overDark
                        readonly property color dark: drop.overLight

                        // A small, soft copy of whatever is under the ink.
                        // Small on purpose: see the shader.
                        readonly property var ground: ShaderEffectSource {
                            sourceItem: root.ground
                            sourceRect: Qt.rect(drop.x, drop.y, drop.width, drop.height)
                            textureSize: Qt.size(96, 54)
                            smooth: true
                            hideSource: false
                        }

                        fragmentShader: "qrc:/lw/view/ink_contrast.frag.qsb"
                    }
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

            // --- a heart in pixels -------------------------------------------

            // Its pixels and the ones flying off it are worked out by the
            // style model; this only says where the heart's middle is and
            // how big one of its pixels is on the screen, and lays a soft
            // light of its own colour behind it.
            Item {
                id: pixels

                objectName: "pixelHeart"

                readonly property bool here: piece.it.type === "pixelHeart"

                // One pixel of the heart, in whole screen pixels so every
                // one of them is the same size.
                readonly property real cell: pixels.here && piece.it.down > 0
                                             ? Math.max(1, Math.round(piece.it.size * root.height
                                                                      / piece.it.down))
                                             : 1
                readonly property point middle: Qt.point(Math.round(piece.it.x * root.width),
                                                         Math.round(piece.it.y * root.height))

                // The colour it was given; the one that stands out most
                // against the wallpaper -- the far side of its colour wheel,
                // and light on a dark wallpaper or deep on a light one --
                // or the album's. A borrowed colour that is not there falls
                // back to the one it was given.
                readonly property color color: {
                    if (!pixels.here) {
                        return "#ffffff";
                    }

                    const mode = piece.it.colorMode;
                    if (mode === "album" && root.accent.a > 0) {
                        return root.shifted(root.accent, piece.it.hueShift);
                    }
                    if (mode === "contrast" && root.wallpaperColor.a > 0) {
                        const w = root.wallpaperColor;
                        const hue = w.hslHue < 0 ? 0.95 : (w.hslHue + 0.5) % 1.0;
                        const light = w.hslLightness > 0.5;
                        return root.shifted(Qt.hsla(hue, w.hslHue < 0 ? 0.0 : 0.75,
                                                    light ? 0.32 : 0.8, 1.0),
                                            piece.it.hueShift);
                    }

                    return piece.tint;
                }

                anchors.fill: parent
                visible: pixels.here
                opacity: pixels.here ? piece.it.opacity : 0

                Shape {
                    id: glow

                    readonly property real reach: pixels.here
                                                  ? piece.it.size * root.height * 1.1 : 0

                    visible: pixels.here && piece.it.glow > 0.001
                    anchors.fill: parent
                    preferredRendererType: Shape.CurveRenderer

                    ShapePath {
                        strokeWidth: -1
                        fillGradient: RadialGradient {
                            centerX: pixels.middle.x
                            centerY: pixels.middle.y
                            centerRadius: glow.reach
                            focalX: pixels.middle.x
                            focalY: pixels.middle.y
                            GradientStop {
                                position: 0.0
                                color: Qt.rgba(pixels.color.r, pixels.color.g, pixels.color.b,
                                               pixels.here ? 0.45 * piece.it.glow : 0)
                            }
                            GradientStop {
                                position: 0.45
                                color: Qt.rgba(pixels.color.r, pixels.color.g, pixels.color.b,
                                               pixels.here ? 0.14 * piece.it.glow : 0)
                            }
                            GradientStop {
                                position: 1.0
                                color: Qt.rgba(piece.tint.r, piece.tint.g, piece.tint.b, 0)
                            }
                        }

                        PathAngleArc {
                            centerX: pixels.middle.x
                            centerY: pixels.middle.y
                            radiusX: glow.reach
                            radiusY: glow.reach
                            startAngle: 0
                            sweepAngle: 360
                        }
                    }
                }

                PixelHeart {
                    anchors.fill: parent
                    squares: pixels.here ? piece.it.squares : []

                    // Grown by the beat in whole screen pixels, so every
                    // pixel of the heart stays the size of every other.
                    pixelSize: pixels.here && piece.it.swell !== undefined
                               ? Math.max(1, Math.round(pixels.cell * piece.it.swell))
                               : pixels.cell
                    middle: pixels.middle
                    color: pixels.color
                    flash: pixels.here && piece.it.flash !== undefined ? piece.it.flash : 0
                }
            }

            // --- a fish -------------------------------------------------------

            // It swims about the middle its place says, on a screen that
            // stands on its end up and down rather than across, and takes its
            // light from the wallpaper it is over.
            SwimmingFish {
                id: fish

                objectName: "sceneFish"

                readonly property bool here: piece.it.type === "fish"
                readonly property bool tall: root.width < root.height
                readonly property real wide: root.width * (fish.here ? piece.it.roam : 0)
                readonly property real high: root.height * (fish.here ? piece.it.roam : 0)

                visible: fish.here
                width: fish.here ? root.width : 0
                height: fish.here ? root.height : 0

                look: fish.here ? piece.it.look : "leaves"
                time: fish.here ? piece.it.time : 0
                pixel: Pixels.ratio > 0 ? 1 / Pixels.ratio : 1
                bright: 1.05

                body: fish.here ? piece.it.color : "#ffffff"
                fins: fish.here ? piece.it.fins : "#ffffff"
                tips: fish.here ? piece.it.tips : "#ffffff"

                upright: fish.tall
                middle: fish.here ? Qt.point(piece.it.x * root.width, piece.it.y * root.height) : Qt.point(0, 0)
                roam: fish.tall ? Qt.size(fish.wide * 0.21, fish.high * 0.30)
                                : Qt.size(fish.wide * 0.35, fish.high * 0.22)
                length: fish.here ? piece.it.size * (fish.tall ? root.width * 0.84
                                                              : Math.min(root.height, root.width / 1.5)) : 0
                pace: 0.24

                wallpaper: fish.here ? root.wallpaperUrl : ""
                wallpaperGround: root.desktopColor
                screenSize: fish.here ? Qt.size(root.width, root.height) : Qt.size(0, 0)
            }

            // --- a Shadertoy shader -----------------------------------------

            // Over the whole screen, or, told not to fill it, in a square as
            // big as its size says and centred where its place says: a
            // shader drawing one shape. Its clock and the sound come from
            // the style model.
            ShadertoyView {
                id: toy

                objectName: "shadertoy"

                fixedColorBufferWidth: root.drawScale < 0.999 && toy.here
                                       ? Math.max(1, Math.round(toy.width * root.drawScale)) : 0
                fixedColorBufferHeight: root.drawScale < 0.999 && toy.here
                                        ? Math.max(1, Math.round(toy.height * root.drawScale)) : 0

                readonly property bool here: piece.it.type === "shadertoy"

                // What the shader says it answers; see the layer's features.
                readonly property var answers: toy.here && piece.it.features !== undefined
                    ? String(piece.it.features).split(",").map(function(f) { return f.trim(); }) : []

                // A shader that places itself fills the screen and is told
                // where to draw.
                readonly property bool placesItself: toy.answers.indexOf("place") >= 0
                                                     || toy.answers.indexOf("across") >= 0
                readonly property bool fills: !toy.here || toy.placesItself
                                              || piece.it.fillScreen !== false
                readonly property real side: toy.here ? piece.it.size * root.height : 0

                visible: toy.here
                width: !toy.here ? 0 : toy.fills ? root.width : toy.side
                height: !toy.here ? 0 : toy.fills ? root.height : toy.side
                x: toy.fills ? 0 : piece.it.x * root.width - toy.side / 2
                y: toy.fills ? 0 : piece.it.y * root.height - toy.side / 2

                // The orb's look is a shader of its own, with a Buffer A of
                // its own and what comes with it: how finely it is drawn,
                // whether it is seen through or mirrors the wallpaper, and
                // how the thread of the one drawn with thread is wound.
                readonly property bool isOrb: toy.answers.indexOf("orb") >= 0
                readonly property string orbLook: toy.isOrb && ["bubble", "metal", "threads"].indexOf(piece.it.look) >= 0
                                                  ? piece.it.look : "glass"
                readonly property var orb: !toy.isOrb ? null
                    : toy.orbLook === "bubble" ? { scale: 0.25, wall: true, across: 0, strand: 0 }
                    : toy.orbLook === "metal" ? { scale: 0.25, wall: true, across: 0, strand: 0 }
                    : toy.orbLook === "threads" ? { scale: 1, wall: false, across: 160, strand: 320 }
                    : { scale: 1, wall: true, across: 0, strand: 0 }

                shader: !toy.here ? "" : toy.isOrb ? "builtin:orb_" + toy.orbLook : piece.it.shader
                bufferA: !toy.here ? "" : toy.orb ? "builtin:orb_" + toy.orbLook + "_sim" : piece.it.bufferA
                strand: toy.orb ? toy.orb.strand : toy.answers.indexOf("strands") >= 0 ? 320 : 0

                readsWallpaper: toy.orb ? toy.orb.wall : toy.answers.indexOf("wallpaper") >= 0
                wallpaper: root.wallpaperUrl
                wallpaperGround: root.desktopColor
                screenSize: Qt.size(Math.round(root.width * toy.pixels), Math.round(root.height * toy.pixels))
                readonly property real pixels: Pixels.ratio > 0 ? Pixels.ratio : 1

                // One with colours of its own is not shown the cover unless
                // it is to take the cover's.
                readonly property bool seesTheCover: toy.answers.indexOf("coverColours") < 0
                                                     || piece.it.coverColours === true
                artwork: toy.here && toy.seesTheCover ? root.artwork : ""
                particles: toy.orb ? toy.orb.across
                           : toy.here && piece.it.particles !== undefined ? piece.it.particles : 0
                dots: toy.answers.indexOf("dots") >= 0
                time: toy.here ? piece.it.time : 0
                timeDelta: toy.here ? piece.it.timeDelta : 0
                frameCount: toy.here ? piece.it.frameCount : 0
                audio: toy.here ? piece.it.audio : []
                additive: toy.here && piece.it.blendMode === "add"
                seeThrough: toy.here && piece.it.seeThrough === true
                tint: toy.here && piece.it.color !== undefined
                      ? root.shifted(piece.it.color, piece.it.hueShift || 0) : "#ffffff"
                glow: toy.here && piece.it.glow !== undefined ? piece.it.glow : 0.35
                // The orb shows no cover, and is told by this whether it
                // has the dark behind it.
                showCover: !toy.here || (toy.isOrb ? piece.it.shade !== false : piece.it.showCover !== false)
                // One that reads the wallpaper is told where it is as well,
                // to read the part that is behind it.
                place: toy.here && (toy.placesItself || toy.readsWallpaper)
                       ? (toy.placesItself || !toy.fills
                          ? Qt.vector3d(piece.it.x, piece.it.y, piece.it.size) : Qt.vector3d(0.5, 0.5, 1))
                       : Qt.vector3d(0, 0, 0)

                // Asked again with every picture it draws, which is what
                // naming the frame is for.
                surroundings: Qt.vector3d(toy.here && piece.it.frameCount >= 0 && root.songPlayed !== null
                                          ? root.songPlayed() : 0,
                                          root.height > 0 ? Math.min(1, root.floorY / root.height) : 1,
                                          root.wallLight)
                rotation: toy.here && !toy.fills && piece.it.rotation !== undefined ? piece.it.rotation : 0
                renderScale: toy.orb ? toy.orb.scale : toy.here ? piece.it.renderScale : 1
            }

        }
    }
}
