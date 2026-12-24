import QtQuick
import "card_specs.js" as Specs

// Which way the words are shown, and the one place that knows the list.
//
// A lyric style is a file of its own under `lyricstyles`, and this is the
// registry of them: an id, the file it lives in, and nothing else. Adding a
// style is adding a line here, a file beside the others and an entry in the
// schema's list of ids. No existing style is touched, and neither is the view
// around them.
//
// Every style is handed this host and reads what it needs from it, which is
// why a style can be written without knowing where the box came from or how
// the colour of the current line was decided.
Item {
    id: host

    // The view model and the lyrics layer's resolved properties.
    required property var lyrics
    required property var words

    // What the current line is drawn in, which the document may have asked
    // to take from the album art.
    required property color activeColor

    required property bool synced
    required property bool animationsEnabled
    required property int easingType

    // The transition, already read from the document, so that every style
    // moves the way the document asks rather than the way it feels like.
    required property bool fadesWords
    required property bool movesColumn
    required property bool scalesLines

    // One row of text and how many rows the box holds.
    required property real lineHeight
    required property real rowHeight
    required property int visibleLines

    // The song's cover, for a style that shows it.
    property url cover: ""

    // What is drawn behind the words: the wallpaper and anything under it.
    // The styles that show it through their letters, or turn it inside out
    // there, read it from here. Null where there is nothing to read.
    property Item ground: null

    // The card the words are in, for a style that is the whole of its card
    // and blends with the desktop as the card would. Null without one.
    property Item card: null

    // The line styles' own colours, read once here so that every one of
    // them agrees on what "the accent" is. The accent can follow the album
    // art; with no art it stays the one chosen.
    readonly property color accentColor: host.words.accentFromAlbum === true
                                         && host.lyrics.accentColor.a > 0
                                         ? host.lyrics.accentColor
                                         : (host.words.accentColor !== undefined
                                            ? host.words.accentColor : "#e3120b")
    readonly property color paperColor: host.words.paperColor !== undefined
                                        ? host.words.paperColor : "#f4f1ea"
    readonly property color panelColor: host.words.panelColor !== undefined
                                        ? host.words.panelColor : "#0b0b0b"

    // A text in capitals, by the language the whole song is in: one line of it
    // may have none of the letters that tell.
    readonly property bool turkish: Specs.isTurkish(host.lyrics.lines.join(" "))
    function capitals(text) {
        return Specs.capitals(text, host.turkish);
    }

    // Movement is left out when the system asks for less of it, as well as
    // whenever nothing is being shown.
    readonly property bool moves: host.animationsEnabled && host.lyrics.reduceMotion !== true

    // The document's duration, against the one every style was timed at: one
    // when it is left alone, two when everything is to take twice as long.
    // The styles that animate for the duration itself read it from `words`;
    // those with a timing of their own ask for that timing here.
    readonly property real usualMs: 400
    readonly property real wantedMs: host.words.durationMs === undefined ? host.usualMs : host.words.durationMs

    // How much slower or faster something that usually takes `totalMs` goes.
    // Slowed down, it still has to be done before the next line comes.
    function paceFor(totalMs) {
        const pace = host.wantedMs / host.usualMs;
        const gap = host.lyrics.activeLineEndMs - host.lyrics.activeLineStartMs;
        if (pace <= 1 || totalMs <= 0 || !(gap > 0)) {
            return pace;
        }
        return Math.min(pace, Math.max(1, gap * 0.8 / totalMs));
    }

    function timed(ms) {
        return Math.round(ms * host.paceFor(ms));
    }

    // The styles whose own change of line is a movement, and so is a cut
    // where the system asks for less of it; and the one that only ever cut.
    // Those fade the new line in instead, over the same duration.
    readonly property var cutsWhenStill: ["karaoke", "typewriter", "pop", "neon", "slab", "tower", "keyword",
                                          "cutout", "rail", "split", "ransom", "ghost", "highlighter", "echo", "lead",
                                          "set", "board", "strips"]
    readonly property bool fadesIn: host.animationsEnabled && host.wantedMs > 0
                                    && (host.chosen === "composition"
                                        || (!host.moves && host.cutsWhenStill.indexOf(host.chosen) >= 0))
    readonly property int line: host.lyrics.activeLineIndex

    onLineChanged: {
        if (host.fadesIn) {
            fadeIn.restart();
        }
    }
    onFadesInChanged: {
        if (!host.fadesIn) {
            fadeIn.stop();
            loader.opacity = 1;
        }
    }

    NumberAnimation {
        id: fadeIn

        target: loader
        property: "opacity"
        from: 0
        to: 1
        duration: host.wantedMs
        easing.type: Easing.OutCubic
    }

    // The styles this build knows. The id is what the document holds.
    readonly property var known: ({
        "messages": "lyricstyles/MessagesStyle.qml",
        "notices": "lyricstyles/NoticesStyle.qml",
        "impact": "lyricstyles/ImpactStyle.qml",
        "sharpen": "lyricstyles/SharpenStyle.qml",
        "mural": "lyricstyles/MuralStyle.qml",
        "lens": "lyricstyles/LensStyle.qml",
        "singalong": "lyricstyles/SingalongStyle.qml",
        "sketch": "lyricstyles/SketchStyle.qml",
        "glide": "lyricstyles/GlideStyle.qml",
        "dust": "lyricstyles/DustStyle.qml",
        "carousel": "lyricstyles/CarouselStyle.qml",
        "clothesline": "lyricstyles/ClotheslineStyle.qml",
        "swell": "lyricstyles/SwellStyle.qml",
        "hinge": "lyricstyles/HingeStyle.qml",
        "ripple": "lyricstyles/RippleStyle.qml",
        "borrow": "lyricstyles/BorrowStyle.qml",
        "telescope": "lyricstyles/TelescopeStyle.qml",
        "drift": "lyricstyles/DriftStyle.qml",
        "ribbon": "lyricstyles/RibbonStyle.qml",
        "balance": "lyricstyles/BalanceStyle.qml",
        "parting": "lyricstyles/PartingStyle.qml",
        "dial": "lyricstyles/DialStyle.qml",
        "list": "lyricstyles/ListStyle.qml",
        "karaoke": "lyricstyles/KaraokeStyle.qml",
        "typewriter": "lyricstyles/TypewriterStyle.qml",
        "single": "lyricstyles/SingleLineStyle.qml",
        "pop": "lyricstyles/WordPopStyle.qml",
        "composition": "lyricstyles/CompositionStyle.qml",
        "fade": "lyricstyles/FadeStyle.qml",
        "depth": "lyricstyles/DepthStyle.qml",
        "spotlight": "lyricstyles/SpotlightStyle.qml",
        "subtitle": "lyricstyles/SubtitleStyle.qml",
        "twoline": "lyricstyles/TwoLineStyle.qml",
        "focus": "lyricstyles/FocusStyle.qml",
        "stack": "lyricstyles/StackStyle.qml",
        "chat": "lyricstyles/ChatStyle.qml",
        "poster": "lyricstyles/PosterStyle.qml",
        "flap": "lyricstyles/FlapStyle.qml",
        "neon": "lyricstyles/NeonStyle.qml",
        "slab": "lyricstyles/SlabStyle.qml",
        "tower": "lyricstyles/TowerStyle.qml",
        "keyword": "lyricstyles/KeywordStyle.qml",
        "cutout": "lyricstyles/CutoutStyle.qml",
        "rail": "lyricstyles/RailStyle.qml",
        "wall": "lyricstyles/WallStyle.qml",
        "swiss": "lyricstyles/SwissStyle.qml",
        "credits": "lyricstyles/CreditsStyle.qml",
        "inverted": "lyricstyles/InvertedStyle.qml",
        "split": "lyricstyles/SplitStyle.qml",
        "ransom": "lyricstyles/RansomStyle.qml",
        "ghost": "lyricstyles/GhostStyle.qml",
        "redacted": "lyricstyles/RedactedStyle.qml",
        "highlighter": "lyricstyles/HighlighterStyle.qml",
        "echo": "lyricstyles/EchoStyle.qml",
        "fold": "lyricstyles/FoldStyle.qml",
        "lead": "lyricstyles/LeadStyle.qml",
        "set": "lyricstyles/SetStyle.qml",
        "board": "lyricstyles/BoardStyle.qml",
        "strips": "lyricstyles/StripsStyle.qml"
    })

    // Which one is actually drawn.
    //
    // Everything but the list needs to know when each word is sung, and a
    // file with no timestamps cannot say. Rather than drawing those styles
    // wrongly, lyrics with no timing fall back to the one style that asks
    // for none.
    // What the words are dressed in: the card they are written on, or
    // nothing.
    property string dress: ""

    readonly property string wanted: host.words.lyricStyle === undefined
                                     ? "list" : host.words.lyricStyle
    readonly property string chosen: (!host.synced || host.known[wanted] === undefined)
                                     ? "list" : wanted

    Loader {
        id: loader

        anchors.fill: parent

        // Handed over as the style is created rather than set afterwards, so
        // that no style ever exists for a moment with nothing to read.
        Component.onCompleted: loader.setSource(host.known[host.chosen], {"host": host})

        Connections {
            target: host
            function onChosenChanged() {
                loader.setSource(host.known[host.chosen], {"host": host});
            }
            // Words in a new card are drawn afresh in it, in its colours at
            // once, rather than fading over from the last card's.
            function onDressChanged() {
                loader.setSource(host.known[host.chosen], {"host": host});
            }
        }
    }
}
