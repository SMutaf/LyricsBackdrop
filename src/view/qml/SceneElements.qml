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

    // Where the box of words is, in this item's pixels, for whatever lights
    // them. Empty where nobody said, which puts a follow-spot back on the
    // position its element was given.
    property rect wordsBox: Qt.rect(0, 0, 0, 0)

    // How far through the song it is, from nothing to one, for an element
    // that shows it, asked for with each picture it draws; and how light the
    // wallpaper is, from black to white, for one drawn differently over a
    // light one. Nothing and black where nobody said.
    property var songPlayed: null
    property real wallLight: 0

    // The wallpaper itself and the colour behind it, for what is seen
    // through or mirrors it.
    property url wallpaperUrl: ""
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
            // Not every kind has a colour or a glow of its own: an image has
            // neither, a record no glow.
            readonly property color tint: root.shifted(piece.it.color !== undefined ? piece.it.color : "#ffffff",
                                                       piece.it.hueShift || 0)
            readonly property real glow: piece.it.glow || 0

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

                rotation: piece.it.rotation || 0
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

                rotation: piece.it.rotation || 0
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

                // Light added to the scene rather than paint laid over it,
                // where the theme asks for it.
                additive: played.here && piece.it.blendMode === "add"
                screenHeight: root.height
            }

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
            // as its size asks.
            SpectrumDevice {
                readonly property bool here: piece.it.type === "spectrumDevice"

                visible: here
                height: here ? piece.it.size * root.height : 0
                width: implicitWidth
                x: here ? piece.it.x * root.width - width / 2 : 0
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

            // --- concert lights ---------------------------------------------

            // A rig of moving heads seen through haze, a wash from below, a
            // follow-spot on the words and a blinder kept for the drops, all
            // added over the wallpaper by one shader across the whole screen.
            // Where that shader cannot run, the quiet rig is a still picture
            // of a lit stage instead.
            Item {
                id: rig

                objectName: "concertLights"

                readonly property bool here: piece.it.type === "lights"

                anchors.fill: parent
                visible: rig.here

                // The words, if the view said where they are; otherwise a
                // box the size of a few lines on the position the element
                // was given.
                readonly property rect spotBox: {
                    if (!rig.here || piece.it.followSpot !== true) {
                        return Qt.rect(0, 0, 0, 0);
                    }

                    if (root.wordsBox.width > 0 && root.wordsBox.height > 0) {
                        return root.wordsBox;
                    }

                    const wide = root.width * 0.4;
                    const tall = root.height * 0.14;
                    return Qt.rect(piece.it.x * root.width - wide / 2,
                                   piece.it.y * root.height - tall / 2, wide, tall);
                }

                // The quiet rig's one colour. Taken from the settings rather
                // than from what the music is doing, because the quiet rig
                // is a still picture: a colour that moved with the song
                // would have the painter paint the whole screen again every
                // frame.
                readonly property color quietColour: {
                    if (!rig.here) {
                        return "#6f86ff";
                    }
                    if (piece.it.palette === "mono") {
                        return piece.it.color;
                    }
                    return piece.it.palette === "warm" ? "#ff8a3c" : "#6f86ff";
                }

                QuietStageLights {
                    anchors.fill: parent
                    visible: rig.here && !lights.drawable

                    count: rig.here ? piece.it.beams : 0
                    beamWidth: rig.here ? piece.it.beamWidth : 0.06

                    color: rig.quietColour
                    washColor: Qt.darker(rig.quietColour, 1.6)
                    wash: rig.here ? piece.it.wash : 0
                    brightness: rig.here ? piece.it.brightnessCap : 0
                }

                StageLights {
                    id: lights

                    anchors.fill: parent
                    visible: rig.here && lights.drawable

                    // Lit at half the screen's size each way and drawn back
                    // up smoothly. Nothing in it has an edge -- the beams are
                    // soft and the smoke is softer -- so a quarter of the
                    // pixels look the same, and the shader runs a quarter as
                    // often. The texture it is drawn into keeps the light as
                    // light: colour with nothing in the alpha, which the
                    // scene graph adds to what is under it exactly as it
                    // would have added the shader's own output.
                    layer.enabled: lights.visible
                    layer.smooth: true
                    layer.textureSize: Qt.size(Math.max(1, Math.ceil(width / 2)),
                                               Math.max(1, Math.ceil(height / 2)))

                    beams: rig.here ? piece.it.beamList : []
                    beamWidth: rig.here ? piece.it.beamWidth : 0.06
                    gather: rig.here ? piece.it.gather : 0

                    haze: rig.here ? piece.it.haze : 0
                    hazeTravelled: rig.here ? piece.it.hazeTravelled : 0

                    wash: rig.here ? piece.it.washNow * piece.it.wash : 0
                    washColor: rig.here ? piece.it.washColor : "#000000"

                    spot: rig.here ? piece.it.spotNow : 0
                    spotColor: rig.here ? piece.it.spotColor : "#ffffff"
                    spotBox: rig.spotBox

                    flash: rig.here ? piece.it.flash : 0
                    cap: rig.here ? piece.it.brightnessCap : 0.55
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
                readonly property real pixels: Screen.devicePixelRatio > 0 ? Screen.devicePixelRatio : 1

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
                showCover: !toy.here || piece.it.showCover !== false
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

                rotation: piece.it.rotation || 0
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

                rotation: piece.it.rotation || 0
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
