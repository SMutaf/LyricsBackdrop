import QtQuick

// The lyrics as they appear on the wallpaper.
//
// It reads one object and nothing else, and every number it draws with comes
// from the style document on that object. That is what keeps this file working
// whether the application is in this process or at the other end of a socket,
// and what makes a new look a document rather than a change here.
//
// The words live in a box with a size of its own, never in the whole screen.
// The box is as tall as the number of lines the document asks for, it stays
// out of the room the desktop keeps for its icons, and anything reaching its
// top or bottom edge fades out instead of being cut off. Unsynced lyrics are
// the reason the box exists: they are a whole song at once, and without a
// bound they ran off both ends of the screen and in under the icons.
//
// Nothing animates between one line and the next. A transition runs for the
// duration the document asks for and then everything stands still, which is
// what lets the application sit on a desktop all day without costing anything.
Item {
    id: root

    required property var lyrics

    // The look to draw. It normally arrives with the lyrics, over the same
    // channel and from the same document; something drawing a look nobody is
    // using yet, such as a thumbnail of a theme, hands over one of its own.
    property var styleOverride: null

    readonly property var style: styleOverride ? styleOverride : lyrics.style

    // The two layers this view knows how to draw. Everything below reads from
    // these maps, so a property added to the schema is readable here the
    // moment it exists.
    readonly property var words: style.lyrics
    readonly property var backdrop: style.background

    // Everything stops when the desktop is covered or the user has hidden the
    // lyrics. Animating what nobody can see is the one thing this application
    // must never spend a frame on.
    readonly property bool animationsEnabled: lyrics.desktopVisible && lyrics.lyricsVisible

    readonly property bool showLyrics: lyrics.lyricsVisible
                                       && lyrics.hasLyrics
                                       && lyrics.connected
                                       && (lyrics.playing || lyrics.paused)

    readonly property bool synced: lyrics.hasSyncedLyrics

    // The current line's colour, which the document may have asked to take
    // from the album art instead. Decided here rather than in each line, so
    // that every line is drawn from one answer.
    readonly property color activeColor: (words.useAlbumArtColor && lyrics.accentColor.a > 0)
                                         ? lyrics.accentColor
                                         : words.activeColor

    // How present the lyrics are: gone when nothing is playing, a little
    // stepped back when paused, full when playing.
    property real presence: !showLyrics ? 0.0 : (lyrics.paused ? words.pausedOpacity : 1.0)

    // --- The transition, as the document describes it ----------------------

    // Each kind includes the one before it, so turning it down takes movement
    // away a step at a time rather than swapping one effect for another.
    readonly property bool fadesWords: words.transition !== "none"
    readonly property bool movesColumn: words.transition === "slide"
                                        || words.transition === "scale"
    readonly property bool scalesLines: words.transition === "scale"

    // Looked up by the name the document holds rather than matched against a
    // list here, so that an easing added to the schema needs no change in
    // this file.
    readonly property int easingType: Easing[root.words.easing] === undefined
                                      ? Easing.OutCubic
                                      : Easing[root.words.easing]

    // --- Where the box goes -------------------------------------------------

    function clamped(value, low, high) {
        return Math.max(low, Math.min(high, value));
    }

    // Where the anchors lay the box out from: the screen, inset by the
    // margin the document asks for. It decides where a box that has not
    // been dragged sits, and nothing more: the box may be dragged or sized
    // past it, and the screen is the only edge it cannot cross.
    readonly property real areaX: words.marginPx
    readonly property real areaY: words.marginPx
    readonly property real areaWidth: Math.max(0, width - words.marginPx * 2)
    readonly property real areaHeight: Math.max(0, height - words.marginPx * 2)

    // One row of text, which is what the box is measured in.
    readonly property real lineHeight: Math.max(1, metrics.height)
    readonly property real rowHeight: lineHeight + words.lineSpacingPx

    readonly property int visibleLines: Math.max(1, words.linesAbove + 1 + words.linesBelow)

    readonly property real boxWidth: Math.min(width, width * words.widthFraction)
    readonly property real boxHeight: Math.min(
        height, Math.max(lineHeight, visibleLines * rowHeight - words.lineSpacingPx))

    readonly property real anchorX: {
        const where = words.anchor;
        if (where === "topLeft" || where === "left" || where === "bottomLeft") {
            return 0.0;
        }
        if (where === "topRight" || where === "right" || where === "bottomRight") {
            return 1.0;
        }
        return 0.5;
    }

    readonly property real anchorY: {
        const where = words.anchor;
        if (where === "topLeft" || where === "top" || where === "topRight") {
            return 0.0;
        }
        if (where === "bottomLeft" || where === "bottom" || where === "bottomRight") {
            return 1.0;
        }
        return 0.5;
    }

    // The nudge is a fraction of the room the anchors use, so a style keeps
    // its proportions on a screen of another size. Clamped to the screen and
    // to nothing else: where the words go is the user's business, and the
    // only place they are no use at all is off the edge.
    readonly property real boxX: clamped(areaX + (areaWidth - boxWidth) * anchorX
                                         + words.offsetX * areaWidth,
                                         0, Math.max(0, width - boxWidth))
    readonly property real boxY: clamped(areaY + (areaHeight - boxHeight) * anchorY
                                         + words.offsetY * areaHeight,
                                         0, Math.max(0, height - boxHeight))

    TextMetrics {
        id: metrics

        // The tallest thing a line can be, which is what a row has to fit.
        text: "Ag"
        font.family: root.words.fontFamily === ""
                     ? Qt.application.font.family
                     : root.words.fontFamily
        font.pixelSize: root.words.fontSizePx
        font.weight: root.words.fontWeight
    }

    Behavior on presence {
        enabled: root.animationsEnabled && root.words.fadeDurationMs > 0
        NumberAnimation {
            duration: root.words.fadeDurationMs
            easing.type: root.easingType
        }
    }

    // The colour behind the wallpaper, which is the whole background when the
    // desktop is set to a plain colour rather than a picture. Transparent
    // until a wallpaper host says otherwise, which is right for the window
    // the view is developed in.
    Rectangle {
        anchors.fill: parent
        color: root.lyrics.desktopColor
        visible: color.a > 0
    }

    // The user's own wallpaper, drawn over that colour. The view is sitting
    // where the wallpaper would otherwise have been drawn, so it has to draw
    // it again.
    Image {
        id: wallpaper

        anchors.fill: parent
        source: root.lyrics.wallpaperUrl
        visible: source.toString() !== ""

        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: true

        // Scaled down once, to the size it is drawn at, rather than kept at
        // whatever size the file happens to be.
        sourceSize.width: width
        sourceSize.height: height
    }

    // The dim area that makes the text readable over any wallpaper, light or
    // dark. It covers the box and a little around it, so the wallpaper is
    // still the wallpaper, and it fades at both ends so it has no visible
    // edge.
    Rectangle {
        id: dim

        readonly property real pad: root.backdrop.dimPadPx

        // Never completely square: a feather of nothing would leave a stop at
        // the same position as the one before it, which is not a gradient.
        readonly property real feather: Math.max(0.0005,
                                                Math.min(0.5, root.backdrop.dimFeather))

        x: root.boxX - pad
        y: root.boxY - pad
        width: root.boxWidth + pad * 2
        height: root.boxHeight + pad * 2

        visible: root.backdrop.enabled && root.backdrop.dimOpacity > 0 && root.presence > 0
        opacity: root.backdrop.dimOpacity * root.presence

        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: dim.feather; color: root.backdrop.dimColor }
            GradientStop { position: 1.0 - dim.feather; color: root.backdrop.dimColor }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // The scene's clock.
    //
    // Once for every frame the screen actually draws, so the motion is as
    // smooth as the display and asleep whenever the display is. The sound is
    // analysed far more slowly than this and a string is drawn far faster
    // than that; moving the scene on here is what keeps the one from
    // stepping the other.
    FrameAnimation {
        running: root.animationsEnabled && root.style.moving === true
        onTriggered: root.style.advance(frameTime * 1000)
    }

    // Whatever the scene holds that goes behind the words.
    SceneElements {
        anchors.fill: parent

        elements: root.style.elements
        behindTheWords: true
    }

    // The box itself. Everything that leaves it is clipped, and the fade at
    // the edges is what keeps the clip from being a cut.
    Item {
        id: box

        objectName: "lyricsBox"

        x: root.boxX
        y: root.boxY
        width: root.boxWidth
        height: root.boxHeight

        clip: true
        visible: root.words.enabled && root.presence > 0
        opacity: root.presence

        // Where in the box the current line is held. The column travels
        // behind it, which is what makes the current line stay where the eye
        // already is while the words move.
        readonly property real holdAt: root.words.linesAbove * root.rowHeight

        // There is something above or below only when the column reaches past
        // the box, and an edge with nothing beyond it is not faded: the first
        // line of an unsynced song is the start of the words, not a line on
        // its way out.
        readonly property real fadeTopPx: column.y < -0.5 ? root.words.edgeFadePx : 0
        readonly property real fadeBottomPx: column.y + column.height > height + 0.5
                                             ? root.words.edgeFadePx : 0

        // The box's own top and bottom, in the column's coordinates, which is
        // where each line knows its position.
        readonly property real viewTop: -column.y
        readonly property real viewBottom: -column.y + height

        Column {
            id: column

            objectName: "lyricsColumn"

            width: parent.width
            spacing: root.words.lineSpacingPx

            // Before the first timestamp there is no current line, so the
            // first line leads and the song appears to be about to start.
            // Unsynced lyrics have no current line at all, and start at the
            // top of the box.
            readonly property int activeIndex: root.synced
                                               ? Math.max(root.lyrics.activeLineIndex, 0)
                                               : 0
            readonly property var activeItem: repeater.count > 0
                                              ? repeater.itemAt(Math.min(activeIndex,
                                                                         repeater.count - 1))
                                              : null

            y: {
                if (!root.synced) {
                    return 0;
                }
                return column.activeItem ? box.holdAt - column.activeItem.y : box.holdAt;
            }

            Behavior on y {
                enabled: root.animationsEnabled && root.movesColumn
                         && root.words.durationMs > 0
                NumberAnimation {
                    duration: root.words.durationMs
                    easing.type: root.easingType
                }
            }

            Repeater {
                id: repeater

                model: root.lyrics.lines

                delegate: LyricsLine {
                    required property string modelData
                    required property int index

                    lineText: modelData
                    distance: index - column.activeIndex

                    // Unsynced lyrics have no line to pick out, so every line
                    // is drawn as the current one would be.
                    isActive: !root.synced || distance === 0

                    // How many rows are worth building at all. One more than
                    // the box holds, so a line fades in at the edge rather
                    // than appearing there.
                    withinWindow: root.synced
                                  ? (distance <= 0
                                     ? -distance <= root.words.linesAbove + 1
                                     : distance <= root.words.linesBelow + 1)
                                  : index <= root.visibleLines

                    words: root.words
                    activeColor: root.activeColor
                    animationsEnabled: root.animationsEnabled
                    fadesWords: root.fadesWords
                    scalesLines: root.scalesLines
                    easingType: root.easingType

                    viewTop: box.viewTop
                    viewBottom: box.viewBottom
                    fadeTopPx: box.fadeTopPx
                    fadeBottomPx: box.fadeBottomPx
                }
            }
        }
    }

    // And whatever goes in front of them.
    SceneElements {
        anchors.fill: parent

        elements: root.style.elements
        behindTheWords: false
    }

    StatusOverlay {
        x: root.areaX
        width: root.areaWidth

        // A margin clear of the bottom edge, where a taskbar usually is.
        y: root.height - root.words.marginPx - height

        lyrics: root.lyrics
        words: root.words
        backdrop: root.backdrop
        animationsEnabled: root.animationsEnabled
        easingType: root.easingType
    }
}
