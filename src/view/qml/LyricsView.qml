import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

import lw.view

import "card_specs.js" as CardSpecs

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

    // Whether the wallpaper is drawn under it. Always on the desktop; off
    // in a gallery's small cards, where a photograph decoded again for
    // every card is what makes a window slow to scroll.
    property bool drawsWallpaper: true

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

    // No words at all: the theme alone. Everything that is there for the
    // words -- the words, the dim behind them, the line naming the song,
    // the card they sit in -- goes with them.
    readonly property bool wordless: words.lyricStyle === "none"

    // How present the lyrics are: gone when nothing is playing or there are
    // to be none, a little stepped back when paused, full when playing.
    // A holo card waiting for the next song to load is kept up too.
    property real presence: (!showLyrics && !holding) || wordless ? 0.0
                            : (lyrics.paused ? words.pausedOpacity : 1.0)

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

    readonly property int visibleLines: Math.max(1, shownWords.linesAbove + 1 + shownWords.linesBelow)

    readonly property real boxWidth: carded ? cardWords.width
                                            : Math.min(width, width * words.widthFraction)
    readonly property real boxHeight: carded ? cardWords.height : Math.min(
        height, Math.max(lineHeight, visibleLines * rowHeight - words.lineSpacingPx))

    // --- the card the words may sit in -------------------------------------

    // With one, the words are inside it, under the album art, and it is the
    // card that the anchors and the nudge place: the words go where it goes.
    // The card decides its own shape and where in it the words go; this
    // only says how big it is.
    // The card on the screen, while there is one.
    property Item card: null

    // One card, of the look chosen, while it is on the screen. Through a
    // flag of its own so that the list is made anew only when one of the
    // two changes and not on every step of a fade.
    readonly property bool cardShown: carded && words.enabled && presence > 0
    readonly property var cardModel: cardShown ? [cardLook] : []

    readonly property bool carded: words.cardStyle !== undefined && words.cardStyle !== "none"
                                   && words.cardStyle !== ""

    // The card's look: one there is, or the first for one there is not -- a
    // theme saved with a card that has since gone still gets one.
    readonly property string cardLook: CardSpecs.looks.indexOf(words.cardStyle) >= 0
                                       ? words.cardStyle : "vinyl"

    // What the card is, from the table it draws itself to: known before it
    // is made, so placing it and the words never waits on it.
    readonly property var cardStyle: CardSpecs.style(cardLook)

    readonly property real cardHeight: carded
                                       ? Math.round(height * clamped(words.cardSize, 0.15, 0.98)
                                                    * cardStyle.share)
                                       : 0
    readonly property real cardWidth: carded ? Math.round(cardHeight * cardStyle.aspect) : 0
    readonly property rect cardWords: CardSpecs.wordsArea(cardLook, cardWidth, cardHeight)
    readonly property int cardFontPx: CardSpecs.fontPx(cardLook, cardWidth, cardHeight)

    // What the anchors place: the card, or the words alone.
    readonly property real outerWidth: carded ? cardWidth : boxWidth
    readonly property real outerHeight: carded ? cardHeight : boxHeight

    // In a card the words are the card's: its size of type, its ink and
    // its paper's colours, how many lines, which way they line up and what
    // edge the letters have. What the look says about them is for words on
    // a wallpaper.
    readonly property var shownWords: carded
                                      ? Object.assign({}, words, {
                                          fontSizePx: cardFontPx,
                                          fontFamily: cardStyle.family,
                                          fontWeight: cardStyle.weight,
                                          lineSpacingPx: Math.round(cardFontPx * (cardStyle.spacing !== undefined
                                                                                  ? cardStyle.spacing : 0.7)),
                                          inactiveColor: cardStyle.quiet,
                                          linesAbove: cardStyle.around,
                                          linesBelow: cardStyle.around,
                                          maxWrappedRows: 2,
                                          textAlignment: cardStyle.align,
                                          textEffect: cardStyle.effect === "dots" || cardStyle.effect === "glow"
                                                      ? "none" : cardStyle.effect,
                                          shadowColor: "#000000",
                                          shadowOpacity: 0.9,
                                          activeScale: 1.0,
                                          // A face drawn on a grid keeps its size,
                                          // or it falls off the grid.
                                          inactiveScale: cardStyle.flat ? 1.0 : 0.92,
                                          edgeFadePx: cardStyle.fade !== undefined
                                                      ? Math.round(cardFontPx * cardStyle.fade)
                                                      : words.edgeFadePx
                                      })
                                      : words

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

    // The bottom of the room the desktop leaves free, which is where a
    // taskbar stops. Anything that belongs along the bottom of the screen
    // belongs along the bottom of this.
    readonly property real floorY: {
        const area = root.lyrics.availableArea;
        if (!area || area.height <= 0) {
            return root.height;
        }

        return Math.min(root.height, area.y + area.height);
    }

    // --- what the words sit under ------------------------------------------

    // Where the record is, if there is one, in this screen's pixels.
    readonly property var recordPlace: root.style.recordPlace
    // A card is on its own on the screen, so there is no record to follow.
    readonly property bool underARecord: words.followsRecord === true && !carded
                                         && recordPlace !== undefined
                                         && recordPlace.present === true

    readonly property real recordSide: root.underARecord
                                       ? Number(recordPlace.size) * height : 0
    readonly property real recordMiddleX: root.underARecord
                                          ? Number(recordPlace.x) * width : 0
    readonly property real recordBottom: root.underARecord
                                         ? Number(recordPlace.y) * height + recordSide / 2 : 0

    // What is between the record and the words: a little air, and the
    // song's name when it is being shown.
    readonly property real recordGap: Math.round(lineHeight * 0.5)
    readonly property bool showTrackLine: words.showTrackLine === true
                                          && (lyrics.trackTitle !== ""
                                              || lyrics.trackArtist !== "")

    // The nudge is a fraction of the room the anchors use, so a style keeps
    // its proportions on a screen of another size. Clamped to the screen and
    // to nothing else: where the words go is the user's business, and the
    // only place they are no use at all is off the edge.
    //
    // Under a record the words follow the record instead: it is the thing
    // on screen, and words that stayed where the anchor put them while it
    // was dragged away would be two scenes rather than one.
    readonly property real outerX: {
        if (root.underARecord) {
            return clamped(root.recordMiddleX - outerWidth / 2, 0, Math.max(0, width - outerWidth));
        }

        return clamped(areaX + (areaWidth - outerWidth) * anchorX + words.offsetX * areaWidth,
                       0, Math.max(0, width - outerWidth));
    }

    readonly property real outerY: {
        if (root.underARecord) {
            const under = root.recordBottom + root.recordGap
                          + (root.showTrackLine ? trackLine.height + root.recordGap : 0);
            return clamped(under, 0, Math.max(0, height - outerHeight));
        }

        return clamped(areaY + (areaHeight - outerHeight) * anchorY + words.offsetY * areaHeight,
                       0, Math.max(0, height - outerHeight));
    }

    readonly property real boxX: carded ? outerX + cardWords.x : outerX
    readonly property real boxY: carded ? outerY + cardWords.y : outerY

    TextMetrics {
        id: metrics

        // The tallest thing a line can be, which is what a row has to fit.
        text: "Ag"
        font.family: root.shownWords.fontFamily === ""
                     ? Qt.application.font.family
                     : root.shownWords.fontFamily
        font.pixelSize: root.shownWords.fontSizePx
        font.weight: root.shownWords.fontWeight
    }

    // --- a holo card dealt from a deck -----------------------------------------
    //
    // The holo card sits on a small deck of others. When the song changes,
    // the card on top is lifted away upwards, fading as it goes, and the
    // one under it, which is the new song's, comes forward into its place.

    readonly property bool decked: cardShown && cardLook === "holo"

    // How far each card behind sits from the one in front: up and to the
    // right, so their edges show along the top and the right side.
    readonly property real deckGap: Math.max(3, Math.round(cardWidth * 0.03))

    // Between songs: the old card stays on top until the new song is all
    // there -- its words found and its cover come and settled -- so that the
    // card dealt is the new song's whole, and not its name with the last
    // song's cover, or no words yet.
    property bool holding: false
    property bool newWordsIn: false
    property bool newCoverIn: false

    function checkDeal() {
        if (!root.holding || !root.newWordsIn) {
            return;
        }
        if (root.newCoverIn) {
            // A cover often comes twice, the player's and then a bigger one:
            // a moment's quiet before dealing lets the second come too.
            coverGrace.stop();
            settle.restart();
        } else if (!coverGrace.running) {
            // The next song off the same record has the same cover, which
            // then never changes: the words alone are enough after a while.
            coverGrace.start();
        }
    }

    Timer {
        id: coverGrace

        interval: 2500
        onTriggered: root.dealNow()
    }

    // The words: dealt on when they next change and there are some, since
    // the old song's may still be there when its name changes.
    Connections {
        target: root.lyrics

        function onLinesChanged() {
            if (root.holding && root.lyrics.hasLyrics) {
                root.newWordsIn = true;
                root.checkDeal();
            }
        }

        function onArtworkChanged() {
            if (root.holding && root.lyrics.artworkUrl.toString() !== "") {
                root.newCoverIn = true;
                root.checkDeal();
            }
        }
    }

    Timer {
        id: settle

        interval: 900
        onTriggered: root.dealNow()
    }

    function dealNow() {
        holdLimit.stop();
        settle.stop();
        coverGrace.stop();
        root.holding = false;
        deal.restart();
    }

    // Long enough for the words and the cover to be found; a song without
    // them is dealt anyway, and the card then goes as it would.
    Timer {
        id: holdLimit

        interval: 8000
        onTriggered: root.dealNow()
    }

    // The song, to know when it changes.
    readonly property string songKey: lyrics.trackTitle + "\u0001" + lyrics.trackArtist
    property string lastSongKey: ""

    // From one, the new card still a place back in the deck, to nought, in
    // front; and from nought to one, how far the old card has gone.
    property real dealing: 0
    property real lifting: 0

    Component.onCompleted: root.lastSongKey = root.songKey

    onSongKeyChanged: {
        const was = root.lastSongKey;
        root.lastSongKey = root.songKey;
        if (was === "" || was === "\u0001" || root.songKey === "\u0001"
                || !root.decked || !root.animationsEnabled || deal.running) {
            return;
        }
        if (root.holding) {
            // Another change while waiting: keep waiting, for this one.
            root.newWordsIn = false;
            root.newCoverIn = false;
            settle.stop();
            coverGrace.stop();
            holdLimit.restart();
            return;
        }
        // The picture of the old card goes over the new one at once, and
        // the new one waits a place back in the deck.
        root.lifting = 0.001;
        root.dealing = 1;
        root.newWordsIn = false;
        root.newCoverIn = false;
        root.holding = true;
        holdLimit.restart();
    }

    ParallelAnimation {
        id: deal

        NumberAnimation {
            target: root
            property: "lifting"
            // Not from nought: the old card has to be over the new one from
            // the first frame, or the new one shows through for a moment.
            from: 0.001
            to: 1
            duration: 800
            easing.type: Easing.InOutQuad
        }

        SequentialAnimation {
            PropertyAction { target: root; property: "dealing"; value: 1 }
            PauseAnimation { duration: 220 }
            NumberAnimation {
                target: root
                property: "dealing"
                to: 0
                duration: 650
                easing.type: Easing.OutCubic
            }
        }

        onFinished: root.lifting = 0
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
    //
    // The two together are the ground, which ink that takes its colour from
    // what is under it reads.
    Item {
        id: ground

        anchors.fill: parent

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
        source: root.drawsWallpaper ? root.lyrics.wallpaperUrl : ""
        visible: source.toString() !== ""

        fillMode: Image.PreserveAspectCrop
        asynchronous: true
        cache: true

        // Scaled down once, to the size it is drawn at, rather than kept at
        // whatever size the file happens to be.
        sourceSize.width: width
        sourceSize.height: height
    }
    }

    // The album art again, blurred past recognition and darkened, over the
    // wallpaper and under everything else.
    //
    // It belongs to the record, which asks for it, but it is drawn here
    // rather than with the record: a record may be in front of the words,
    // and a backdrop in front of the words is a backdrop over the words.
    AlbumBackdrop {
        id: albumBackdrop

        anchors.fill: parent

        visible: root.recordPlace !== undefined && root.recordPlace.present === true
                 && root.recordPlace.backdrop === true
                 && root.lyrics.artworkUrl.toString() !== "" && root.presence > 0

        artwork: visible ? root.lyrics.artworkUrl : ""
        opacity: root.presence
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

        // A card is its own ground for the words.
        // Not under a card: the card is what the words read against, and the
        // dim would only show as a box round it -- through it, for glass.
        visible: root.backdrop.enabled && root.backdrop.dimOpacity > 0 && root.presence > 0
                 && !root.carded
                 && !root.carded
        opacity: root.backdrop.dimOpacity * root.presence

        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: dim.feather; color: root.backdrop.dimColor }
            GradientStop { position: 1.0 - dim.feather; color: root.backdrop.dimColor }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // Whatever this view is drawing is told whether a song is playing: a
    // record turns while one is. Here rather than on the view model, because
    // a card drawing a theme of its own draws that theme's scene and not the
    // one the view model holds.
    Binding {
        target: root.style
        property: "playing"
        value: root.lyrics.playing && root.animationsEnabled
    }

    // The scene's clock.
    //
    // Once for every frame the screen actually draws, so the motion is as
    // smooth as the display and asleep whenever the display is. The sound is
    // analysed far more slowly than this and a string is drawn far faster
    // than that; moving the scene on here is what keeps the one from
    // stepping the other.
    FrameAnimation {
        // Named so that something driving this scene on its own clock can
        // find it and switch it off. The offscreen preview does exactly
        // that: it pins the step so two runs come out the same, and a
        // second clock running beside it moves the scene on twice.
        objectName: "sceneClock"

        running: root.animationsEnabled && root.style.moving === true
        onTriggered: root.style.advance(frameTime * 1000)
    }

    // Everything drawn over the wallpaper, gathered so that the bloom can
    // read it: the scene behind the words, the words, and the scene in
    // front of them. The wallpaper is left out on purpose. Bloomed, a
    // bright sky or a white wall would glow everywhere.
    Item {
        id: lit

        anchors.fill: parent

        // Whatever the scene holds that goes behind the words.
        SceneElements {
            id: behindScene

            anchors.fill: parent

            scene: root.style.scene
            artwork: root.lyrics.artworkUrl
            accent: root.lyrics.accentColor
            wallpaperColor: root.lyrics.wallpaperColor
            ground: ground
            floorY: root.floorY
            wordsBox: Qt.rect(root.boxX, root.boxY, root.boxWidth, root.boxHeight)
            behindTheWords: true
        }

        // The deck under a holo card: the edges of two more cards, each a
        // step further up and to the right, and in more shade.
        Repeater {
            model: root.decked ? 2 : 0

            Item {
                id: back

                required property int index

                readonly property int place: back.index + 1
                readonly property real corner: Math.min(root.words.cardRadiusPx, Math.round(root.cardWidth * 0.045))

                x: Math.round(root.outerX)
                y: Math.round(root.outerY)
                width: Math.round(root.cardWidth)
                height: Math.round(root.cardHeight)
                z: -back.index
                opacity: root.presence

                transform: Translate {
                    x: root.deckGap * back.place
                    y: -root.deckGap * back.place
                }

                Shape {
                    anchors.fill: parent

                    ShapePath {
                        strokeColor: Qt.rgba(0, 0, 0, 0.35)
                        strokeWidth: 1
                        fillGradient: LinearGradient {
                            x1: 0
                            y1: 0
                            x2: back.width
                            y2: back.height
                            GradientStop { position: 0.0; color: "#f3c9e8" }
                            GradientStop { position: 0.3; color: "#c7c2f5" }
                            GradientStop { position: 0.55; color: "#a9e3f2" }
                            GradientStop { position: 0.8; color: "#f6e6b0" }
                            GradientStop { position: 1.0; color: "#f0c6e4" }
                        }

                        PathRectangle { width: back.width; height: back.height; radius: back.corner }
                    }
                }

                // Further back, further into the front card's shade.
                Rectangle {
                    anchors.fill: parent
                    radius: back.corner
                    color: Qt.rgba(0.05, 0.04, 0.12, 0.22 + 0.2 * back.index)
                }
            }
        }

        // The card, under the words and over whatever is behind them.
        //
        // Made afresh whenever it appears or its look changes, rather than
        // kept and shown: what it draws is drawn into layers, and layers
        // under an item that was hidden when they were made are not made
        // again when it is shown -- the card came back as its black shadow
        // alone.
        Repeater {
            model: root.cardModel

            onItemAdded: (index, item) => root.card = item
            onItemRemoved: (index, item) => {
                if (root.card === item) {
                    root.card = null;
                }
            }

            delegate: LyricCard {
                required property string modelData

                objectName: "lyricCard"

                // What a glass card is seen through, from the back forward.
                behind: [ground, albumBackdrop, behindScene]

                // On whole pixels: between two, everything on the card is
                // drawn half in each and blurs.
                x: Math.round(root.outerX)
                y: Math.round(root.outerY)
                width: Math.round(root.cardWidth)
                height: Math.round(root.cardHeight)

                opacity: root.presence

                // While it is dealt, the card comes forward from the place
                // behind.
                transform: Translate {
                    x: root.deckGap * root.dealing
                    y: -root.deckGap * root.dealing
                }

                look: modelData
                artwork: root.lyrics.artworkUrl
                accent: root.lyrics.accentColor
                radius: root.words.cardRadiusPx
                shadow: root.words.cardShadow
                tint: root.words.cardTint
                spinning: root.lyrics.playing && root.animationsEnabled

                title: root.lyrics.trackTitle
                artist: root.lyrics.trackArtist
                rhythm: root.lyrics.rhythm
                lineNumber: Math.max(0, root.lyrics.activeLineIndex + 1)
                lineCount: root.lyrics.lines.length

                // How far through the song, as far as the words tell: the
                // player does not say how long a song is, and the words do.
                progress: root.lyrics.lines.length > 1 && root.lyrics.activeLineIndex >= 0
                          ? (root.lyrics.activeLineIndex + 1) / root.lyrics.lines.length
                          : 0
            }
        }

        // The card being lifted away: a picture of the top card, taken now
        // and then while it lies there, so that when the song changes the
        // picture is still of the old song.
        Item {
            id: lifted

            readonly property real bleed: Math.round(root.cardHeight * 0.08)

            x: Math.round(root.outerX) - lifted.bleed
            y: Math.round(root.outerY) - lifted.bleed
            width: Math.round(root.cardWidth) + lifted.bleed * 2
            height: Math.round(root.cardHeight) + lifted.bleed * 2
            // Never quite hidden while it waits: a hidden picture is not
            // taken, and would be taken afresh, of the new song, when shown.
            visible: root.decked
            opacity: root.lifting > 0 && root.lifting < 1
                     ? root.presence * (1 - Math.pow(root.lifting, 1.4)) : 0.004

            transform: [
                Rotation {
                    origin.x: lifted.width / 2
                    origin.y: lifted.height / 2
                    angle: -6 * root.lifting
                },
                Translate { y: -root.cardHeight * 0.75 * root.lifting }
            ]

            ShaderEffectSource {
                id: lastCard

                anchors.fill: parent
                sourceItem: root.decked ? root.card : null
                sourceRect: Qt.rect(-lifted.bleed, -lifted.bleed, lifted.width, lifted.height)
                live: false
            }

            Timer {
                interval: 1000
                repeat: true
                running: root.decked && !deal.running && !root.holding
                triggeredOnStart: true
                onTriggered: lastCard.scheduleUpdate()
            }
        }

        // The song's name, between whatever is above and the words.
        Text {
            id: trackLine

            objectName: "trackLine"

            x: root.boxX
            width: root.boxWidth
            y: root.boxY - height - root.recordGap

            // A card says what is playing itself.
            visible: root.showTrackLine && root.presence > 0 && !root.carded
            opacity: root.presence * 0.85

            text: root.lyrics.trackArtist === ""
                  ? root.lyrics.trackTitle
                  : root.lyrics.trackTitle + " · " + root.lyrics.trackArtist

            color: root.shownWords.inactiveColor
            elide: Text.ElideRight

            font.family: root.words.fontFamily === ""
                         ? Qt.application.font.family
                         : root.words.fontFamily
            font.pixelSize: Math.max(10, Math.round(root.words.fontSizePx * 0.5))
            font.weight: root.words.fontWeight

            horizontalAlignment: root.words.textAlignment === "left"
                                 ? Text.AlignLeft
                                 : (root.words.textAlignment === "right"
                                    ? Text.AlignRight : Text.AlignHCenter)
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
            // A dealt card's words come up as it settles.
            opacity: root.presence * (1 - root.dealing)

            // On a board of lamps the words are lit on its lamps.
            // On a board of lamps the words are lit on its lamps; behind glass
            // lit from inside, they glow.
            layer.enabled: root.carded && (root.cardStyle.effect === "dots" || root.cardStyle.effect === "glow")
            layer.effect: root.cardStyle.effect === "glow" ? glowEffect : dotsEffect

            Component {
                id: dotsEffect

                DotMatrix {
                    pitch: CardSpecs.parts(root.cardLook, root.cardWidth, root.cardHeight).ledPitch
                }
            }

            Component {
                id: glowEffect

                MultiEffect {
                    shadowEnabled: true
                    shadowColor: "#7fe0ff"
                    shadowBlur: 0.45
                    shadowOpacity: 0.8
                    shadowHorizontalOffset: 0
                    shadowVerticalOffset: 0
                }
            }

            // Which way the words are shown is a choice of its own, made apart
            // from the theme: the host picks the style and hands it everything
            // it needs.
            LyricStyleHost {
                anchors.fill: parent

                lyrics: root.lyrics
                words: root.shownWords
                activeColor: root.carded ? root.cardStyle.ink : root.activeColor

                synced: root.synced
                animationsEnabled: root.animationsEnabled
                easingType: root.easingType

                fadesWords: root.fadesWords
                movesColumn: root.movesColumn
                scalesLines: root.scalesLines

                lineHeight: root.lineHeight
                rowHeight: root.rowHeight
                visibleLines: root.visibleLines
            }
        }

        // And whatever goes in front of them.
        SceneElements {
            anchors.fill: parent

            scene: root.style.scene
            artwork: root.lyrics.artworkUrl
            accent: root.lyrics.accentColor
            wallpaperColor: root.lyrics.wallpaperColor
            ground: ground
            floorY: root.floorY
            wordsBox: Qt.rect(root.boxX, root.boxY, root.boxWidth, root.boxHeight)
            behindTheWords: false
        }
    }

    // The glow of whatever is bright in that, over all of it.
    //
    // Done on a quarter-sized copy, which is what keeps it cheap: the
    // bright parts picked out, blurred across and then down, and added back
    // on top as light. Off, and nothing here is drawn or rendered at all.
    Item {
        id: bloom

        anchors.fill: parent

        readonly property var settings: root.style.bloom
        readonly property bool on: settings !== undefined && settings.present === true
                                   && settings.intensity > 0.001
                                   && width > 0 && height > 0

        readonly property int smallWidth: Math.max(1, Math.round(width / 4))
        readonly property int smallHeight: Math.max(1, Math.round(height / 4))

        // How far one tap of the blur steps, in pixels of the small copy.
        readonly property real reach: on ? Math.max(0.25, settings.radius) * 1.5 : 1.0

        visible: on

        ShaderEffect {
            id: bright

            width: bloom.smallWidth
            height: bloom.smallHeight

            property var source: ShaderEffectSource {
                sourceItem: bloom.on ? lit : null
                textureSize: Qt.size(bloom.smallWidth, bloom.smallHeight)
                smooth: true
                hideSource: false
            }

            property real threshold: bloom.on ? bloom.settings.threshold : 1.0
            property real knee: 0.15

            fragmentShader: "qrc:/lw/view/bloom_bright.frag.qsb"
        }

        ShaderEffect {
            id: across

            width: bloom.smallWidth
            height: bloom.smallHeight

            property var source: ShaderEffectSource {
                sourceItem: bright
                smooth: true
                hideSource: true
            }

            property vector2d step: Qt.vector2d(bloom.reach / bloom.smallWidth, 0)

            fragmentShader: "qrc:/lw/view/bloom_blur.frag.qsb"
        }

        ShaderEffect {
            id: down

            width: bloom.smallWidth
            height: bloom.smallHeight

            property var source: ShaderEffectSource {
                sourceItem: across
                smooth: true
                hideSource: true
            }

            property vector2d step: Qt.vector2d(0, bloom.reach / bloom.smallHeight)

            fragmentShader: "qrc:/lw/view/bloom_blur.frag.qsb"
        }

        ShaderEffect {
            objectName: "bloom"

            anchors.fill: parent

            property var source: ShaderEffectSource {
                sourceItem: down
                smooth: true
                hideSource: true
            }

            property real intensity: bloom.on ? bloom.settings.intensity : 0.0

            fragmentShader: "qrc:/lw/view/bloom_add.frag.qsb"
        }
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
