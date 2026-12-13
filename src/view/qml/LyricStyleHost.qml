import QtQuick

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

    // The styles this build knows. The id is what the document holds.
    readonly property var known: ({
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
        "neon": "lyricstyles/NeonStyle.qml"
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
