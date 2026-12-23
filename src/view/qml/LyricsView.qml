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

    // A small picture to draw in its place where it is not: a style that shows
    // what is behind it has nothing to show in a gallery without one.
    property url standIn: ""

    // A cover and its colours for the card of a song that has none, which is
    // how the settings window's own sample song has one. Only its card: a
    // theme is shown as it is drawn without.
    property url sampleArt: ""
    property var samplePalette: []
    readonly property bool sampled: root.lyrics.artworkUrl.toString() === "" && root.sampleArt.toString() !== ""

    // How finely the scene's shaders and ink are worked out: one on the
    // desktop, less in the editor's small preview. The words are not
    // affected.
    property real drawScale: 1.0

    readonly property var style: styleOverride ? styleOverride : lyrics.style

    // The two layers this view knows how to draw. Everything below reads from
    // these maps, so a property added to the schema is readable here the
    // moment it exists.
    readonly property var words: style.lyrics
    // What is drawn under everything else, for a style that shows it
    // through its letters. Named apart from the item itself so that a
    // property called ground can be bound to it without reading itself.
    readonly property Item groundLayer: ground
    readonly property var backdrop: style.background

    // Everything stops when the desktop is covered or the user has hidden the
    // lyrics. Animating what nobody can see is the one thing this application
    // must never spend a frame on.
    readonly property bool animationsEnabled: lyrics.desktopVisible && lyrics.lyricsVisible

    // The system's own "less motion" (Windows' animation effects off): the
    // solid cards stop swaying and lines stop growing as they change. What
    // the cards show -- the meters with the sound, the reels turning, the
    // deck's breath and the deal -- carries on: it is the look itself, and
    // many turn the setting off for speed alone.
    readonly property bool lessMotion: lyrics.reduceMotion === true
    readonly property bool moving: animationsEnabled

    // How far through the song, from nothing to one, by its length and not by
    // its words: it runs on as evenly through a break as through a verse.
    //
    // Where the player says the song is, and where a bar has got to, are never
    // quite the same: a player tells it now and then, and a little off. Put
    // right at once a bar would hop at each telling, so the difference is worn
    // away over half a second instead. A bar moved along in the song, or sent
    // back to the start by the next one, glides there the same way.
    property real played: 0
    property real playedOff: 0

    function movePlayed(seconds) {
        root.playedOff = Math.abs(root.playedOff) < 0.0001 ? 0 : root.playedOff * Math.exp(-seconds / 0.16);
        root.played = Math.max(0, Math.min(1, root.lyrics.playedFractionNow() + root.playedOff));
    }

    function tellPlayed() {
        const eased = root.carded && root.animationsEnabled;
        root.playedOff = eased ? root.played - root.lyrics.playedFractionNow() : 0;
        if (!eased) {
            root.movePlayed(0);
        }
    }

    // The same for the scene, which asks for it as it draws.
    function playedNow() {
        return Math.max(0, Math.min(1, root.lyrics.playedFractionNow() + root.playedOff));
    }

    // With every frame the screen shows. A few times a second would do for a
    // bar that moves three pixels in one, but it is seen as ticks, and more so
    // on a card where the way round is several times its width. It costs
    // nothing more: measured, the window is drawn with every frame while a song
    // plays whether this moves or not.
    FrameAnimation {
        running: root.carded && root.animationsEnabled && (root.lyrics.playing || root.playedOff !== 0)
        onTriggered: root.movePlayed(Math.max(0, Math.min(1, frameTime)))
    }

    Connections {
        target: root.lyrics
        function onPositionTold() { root.tellPlayed(); }
        function onTrackChanged() { root.tellPlayed(); }
        function onLinesChanged() { root.tellPlayed(); }
    }

    // A change of card is a short fade in of the new one, rather than a cut.
    property real modeFade: 1

    NumberAnimation {
        id: modeIn
        target: root
        property: "modeFade"
        from: 0
        to: 1
        duration: 420
        easing.type: Easing.OutCubic
    }

    // Only a change from one card that was chosen to another: a look that
    // changes in the view's first moments is the style arriving, not a
    // choice.
    readonly property double bornAt: Date.now()

    onCardLookChanged: {
        if (Date.now() - root.bornAt > 2000 && root.carded && root.animationsEnabled
                && root.presence > 0) {
            modeIn.restart();
        }
    }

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

    // No words on the wallpaper: the theme alone. What is there for them --
    // the dim behind them, the line naming the song -- goes with them.
    //
    // A card is not: it is a thing of its own, with words of its own in it,
    // and what is chosen for the ones on the wallpaper says nothing of it.
    readonly property bool wordless: words.lyricStyle === "none" && !carded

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
    readonly property bool scalesLines: words.transition === "scale" && !lessMotion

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
    readonly property real rowHeight: lineHeight + shownWords.lineSpacingPx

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

    // The words' colours on the card: as its table has them, or as its
    // colour setting turns them.
    readonly property color cardInk: card !== null ? card.wordsInk : cardStyle.ink
    readonly property color cardQuiet: card !== null ? card.wordsQuiet : cardStyle.quiet

    readonly property bool carded: words.cardStyle !== undefined && words.cardStyle !== "none"
                                   && words.cardStyle !== ""

    // The card's look: one there is, or the first for one there is not -- a
    // theme saved with a card that has since gone still gets one.
    readonly property string cardLook: words.cardStyle === "cyber"
                                       ? (words.cardCyberLook === "shard" ? "cybershard"
                                          : words.cardCyberLook === "sign" ? "cybersign" : "cyber")
                                       : words.cardStyle === "tape"
                                       ? (words.cardTapeLook === "clear" ? "tapeclear"
                                          : words.cardTapeLook === "pocket" ? "tapepocket" : "tape")
                                       : words.cardStyle === "cinema"
                                       ? (words.cardCinemaLook === "wide" ? "cinemawide" : "cinema")
                                       : words.cardStyle === "capsule"
                                       ? (words.cardCapsuleLook === "classic" ? "capsuleclassic" : "capsule")
                                       : CardSpecs.looks.indexOf(words.cardStyle) >= 0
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
                                          inactiveColor: root.cardQuiet,
                                          linesAbove: cardStyle.above !== undefined
                                                      ? cardStyle.above : cardStyle.around,
                                          linesBelow: cardStyle.around,
                                          fitRow: true,
                                          // A card shows its words its own way,
                                          // whatever is chosen for the words on
                                          // the wallpaper; and a typed card has
                                          // its own say about the caret.
                                          lyricStyle: cardStyle.layout,
                                          showCaret: cardStyle.caret === true,
                                          textAlignment: cardStyle.align,
                                          textEffect: cardStyle.effect === "dots" || cardStyle.effect === "glow"
                                                      ? "none" : cardStyle.effect,
                                          shadowColor: "#000000",
                                          shadowOpacity: 0.9,
                                          activeScale: 1.0,
                                          // A face drawn on a grid keeps its size,
                                          // or it falls off the grid.
                                          inactiveScale: cardStyle.flat ? 1.0
                                                         : cardStyle.small !== undefined ? cardStyle.small : 0.92,
                                          // For the layout that sets one line large.
                                          softness: cardStyle.soft,
                                          quietAt: cardStyle.quietAt,
                                          tracking: cardStyle.tracking,
                                          leading: cardStyle.leading,
                                          leadMiddle: cardStyle.middle === true,
                                          captionPlate: cardStyle.plate !== false,
                                          // What else the card's own layouts ask
                                          // of it, and how many pixels one of its
                                          // units is.
                                          card: cardStyle,
                                          cardUnit: cardStyle.sheet !== undefined
                                                    ? cardWidth / cardStyle.sheet[0] : 1,
                                          cardGrid: cardLook === "led"
                                                    ? CardSpecs.parts(cardLook, cardWidth, cardHeight).ledPitch : 0,
                                          // The card's own, and never more than a
                                          // third of its room for the words: the
                                          // wallpaper's fade is sized for a screen,
                                          // and in a card it reaches the line sung.
                                          maxWrappedRows: cardStyle.rows !== undefined ? cardStyle.rows : 2,
                                          edgeFadePx: Math.round(Math.min(cardWords.height * 0.3,
                                                                          cardFontPx * (cardStyle.fade !== undefined
                                                                                        ? cardStyle.fade : 0.6)))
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

    // --- the song's name over the words -----------------------------------

    // Where the scene's record, or the one thing in it that is moved about
    // like one, is, for the preview to take hold of. The words do not follow
    // it: they are placed on their own.
    readonly property var recordPlace: root.style.recordPlace

    // What is between the song's name, when it is shown, and the words: a
    // little air.
    readonly property real recordGap: Math.round(lineHeight * 0.5)
    readonly property bool showTrackLine: words.showTrackLine === true
                                          && (lyrics.trackTitle !== ""
                                              || lyrics.trackArtist !== "")

    // The nudge is a fraction of the room the anchors use, so a style keeps
    // its proportions on a screen of another size. Clamped to the screen and
    // to nothing else: where the words go is the user's business, and the
    // only place they are no use at all is off the edge.
    //
    // The words are the words' own: whatever the theme draws, and wherever
    // it is dragged, they stay where the anchor and the nudge put them.
    readonly property real outerX: clamped(areaX + (areaWidth - outerWidth) * anchorX
                                           + words.offsetX * areaWidth,
                                           0, Math.max(0, width - outerWidth))

    readonly property real outerY: clamped(areaY + (areaHeight - outerHeight) * anchorY
                                           + words.offsetY * areaHeight,
                                           0, Math.max(0, height - outerHeight))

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

    // --- a holo card between songs ------------------------------------------
    //
    // When the song changes, the holo card goes white. It stays so until the
    // new song is all there -- its words found and its cover come and
    // settled -- and then the white lifts slowly off it, the new cover and
    // words coming up through it as the foil turns to the album's colour.

    readonly property bool holo: cardShown && cardLook === "holo"

    // A wait on the clock the animations run on, the same one the white
    // fades on, so the two keep step.
    component Wait: SequentialAnimation {
        id: wait

        property int interval: 1000
        signal triggered

        PauseAnimation { duration: wait.interval }
        ScriptAction { script: wait.triggered() }
    }

    // Between songs: from the change until the new song is all there.
    property bool holding: false

    // How white the card is, from nought to one: quick to go white, slow to
    // come back.
    property real blank: 0
    property bool blanking: false
    Behavior on blank {
        enabled: root.animationsEnabled
        NumberAnimation {
            duration: root.blanking ? 450 : 2400
            easing.type: Easing.InOutSine
        }
    }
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

    Wait {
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

    Wait {
        id: settle

        interval: 900
        onTriggered: root.dealNow()
    }

    // Everything is in: the white lifts, and the card is the new song's.
    function dealNow() {
        holdLimit.stop();
        settle.stop();
        coverGrace.stop();
        root.holding = false;
        root.blanking = false;
        root.blank = 0;
    }

    // Long enough for the words and the cover to be found; a song without
    // them is dealt anyway, and the card then goes as it would.
    Wait {
        id: holdLimit

        interval: 8000
        onTriggered: root.dealNow()
    }

    // The song, to know when it changes.
    readonly property string songKey: lyrics.trackTitle + "\u0001" + lyrics.trackArtist
    property string lastSongKey: ""


    // The holo card breathes while a song plays, rising and sinking a hair.
    // It settles flat when the music stops.
    readonly property bool breathing: holo && moving && lyrics.playing
    property real breath: 0
    property real breathDepth: breathing ? Math.max(1.5, cardHeight * 0.007) : 0

    Behavior on breathDepth {
        NumberAnimation { duration: 1200; easing.type: Easing.InOutSine }
    }

    NumberAnimation on breath {
        from: 0
        to: 2 * Math.PI
        duration: 4200
        loops: Animation.Infinite
        running: root.breathDepth > 0
    }

    // --- a card that is a thing ---------------------------------------------
    //
    // A tape and a pocket player are shown as the things they are: turned a
    // little in space, so the face is seen in perspective and the body's top
    // and right side show behind it. The face and the words on it are turned
    // by one matrix; SolidBody draws the sides with the same turn. While a
    // song plays the thing sways a degree or two, as if held.

    readonly property bool solid: cardShown && (cardLook === "cassette" || cardLook === "pocket")

    property real sway: 0

    NumberAnimation on sway {
        from: 0
        to: 2 * Math.PI
        duration: 11000
        loops: Animation.Infinite
        running: root.solid && root.moving && !root.lessMotion && root.lyrics.playing
    }

    readonly property real solidTurnY: solid ? -17 + 2.5 * Math.sin(sway) : 0
    readonly property real solidTurnX: solid ? 7 + 1.2 * Math.cos(sway) : 0
    // As thick as the real thing: a tape is 12 mm to its 100, the player
    // about 10 to its 62.
    readonly property real solidDepth: cardLook === "cassette" ? cardWidth * 0.12
                                     : cardLook === "pocket" ? cardWidth * 0.16 : 0
    readonly property real solidDistance: Math.max(1200, cardWidth * 3.2)

    // The turn and the perspective, as a matrix for an item whose top left
    // is at (ix, iy): the face's middle stays where it is, and every point
    // of the face is moved to where the turned face shows it.
    function solidMatrix(ix, iy) {
        if (!root.solid) {
            return Qt.matrix4x4();
        }
        const ay = root.solidTurnY * Math.PI / 180;
        const ax = root.solidTurnX * Math.PI / 180;
        // The turn's rows, about the upright axis and then the level one,
        // for points with no depth.
        const r00 = Math.cos(ay);
        const r01 = 0;
        const r10 = Math.sin(ax) * Math.sin(ay);
        const r11 = Math.cos(ax);
        const r20 = -Math.cos(ax) * Math.sin(ay);
        const r21 = Math.sin(ax);
        const d = root.solidDistance;
        const cx = Math.round(root.outerX) + Math.round(root.cardWidth) / 2 - ix;
        const cy = Math.round(root.outerY) + Math.round(root.cardHeight) / 2 - iy;
        const k = r20 * cx + r21 * cy;
        return Qt.matrix4x4(
            r00 - cx * r20 / d, r01 - cx * r21 / d, 0, -(r00 * cx + r01 * cy) + cx * (1 + k / d),
            r10 - cy * r20 / d, r11 - cy * r21 / d, 0, -(r10 * cx + r11 * cy) + cy * (1 + k / d),
            0, 0, 0, 0,
            -r20 / d, -r21 / d, 0, 1 + k / d);
    }

    // How far the card is lifted now.
    function breathAt(place) {
        return -root.breathDepth * Math.sin(root.breath - place * 0.85);
    }

    Component.onCompleted: {
        root.lastSongKey = root.songKey;
        root.movePlayed(0);
    }

    onSongKeyChanged: {
        const was = root.lastSongKey;
        root.lastSongKey = root.songKey;
        if (was === "" || was === "\u0001" || root.songKey === "\u0001"
                || !root.holo || !root.moving) {
            return;
        }
        // Another change while waiting keeps it waiting, for this one.
        root.newWordsIn = false;
        root.newCoverIn = false;
        settle.stop();
        coverGrace.stop();
        holdLimit.restart();
        root.holding = true;
        root.blanking = true;
        root.blank = 1;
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
        source: root.drawsWallpaper ? root.lyrics.wallpaperUrl : root.standIn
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
    // still the wallpaper, and it fades out towards every side alike, so it
    // has no visible edge anywhere.
    ShaderEffect {
        id: dim

        readonly property real pad: root.backdrop.dimPadPx

        // Never completely square: a fade over nothing would be an edge.
        readonly property real feather: Math.max(0.0005,
                                                Math.min(0.5, root.backdrop.dimFeather))

        x: root.boxX - pad
        y: root.boxY - pad
        width: root.boxWidth + pad * 2
        height: root.boxHeight + pad * 2

        // Not under a card: the card is what the words read against, and the
        // dim would only show as a box round it -- through it, for glass.
        readonly property bool wanted: root.backdrop.enabled && root.backdrop.dimOpacity > 0
                                       && root.presence > 0 && !root.carded && !root.wordless
        // Where nothing can run a shader, the plain dim below instead.
        readonly property bool shaded: GraphicsInfo.api !== GraphicsInfo.Software

        visible: dim.wanted && dim.shaded
        opacity: root.backdrop.dimOpacity * root.presence

        property color colour: root.backdrop.dimColor
        // The fade reaches as far in from the sides as from the top and
        // bottom, in pixels, as long as the box is wide enough to hold it.
        property real featherY: dim.feather
        property real featherX: Math.min(0.5, dim.feather * dim.height / Math.max(1, dim.width))

        fragmentShader: "qrc:/lw/view/soft_dim.frag.qsb"
    }

    // The same dim drawn without a shader, softened at the top and bottom.
    Rectangle {
        x: dim.x
        y: dim.y
        width: dim.width
        height: dim.height
        visible: dim.wanted && !dim.shaded
        opacity: dim.opacity

        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: dim.feather; color: dim.colour }
            GradientStop { position: 1.0 - dim.feather; color: dim.colour }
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

        // The scene between the card and the words: the words go over the
        // scene's front layer, which is otherwise over them.
        readonly property bool sceneUnderTheWords: root.style.sceneStacking === "middle"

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
            songPlayed: root.playedNow
            wallLight: root.lyrics.backdropLightness
            wallpaperUrl: root.lyrics.wallpaperUrl
            desktopColor: root.lyrics.desktopColor
            behindTheWords: true
            drawScale: root.drawScale
        }

        // The body of a card that is a thing, behind its face.
        SolidBody {
            readonly property real margin: Math.ceil(root.solidDepth * 2)

            visible: root.solid && root.presence > 0
            opacity: root.presence * root.modeFade
            x: Math.round(root.outerX) - margin
            y: Math.round(root.outerY) - margin
            width: root.solid ? Math.round(root.cardWidth) + margin * 2 : 0
            height: root.solid ? Math.round(root.cardHeight) + margin * 2 : 0

            faceX: margin
            faceY: margin
            faceWidth: Math.round(root.cardWidth)
            faceHeight: Math.round(root.cardHeight)
            corner: root.card !== null && root.card.corner !== undefined ? root.card.corner : 0
            depth: root.solidDepth
            turnY: root.solidTurnY
            turnX: root.solidTurnX
            distance: root.solidDistance
            material: root.cardLook === "pocket" ? "chrome" : "plastic"
            colour: Qt.tint("#b9bcc8", Qt.rgba(root.lyrics.accentColor.r, root.lyrics.accentColor.g,
                                                root.lyrics.accentColor.b, 0.18 * root.lyrics.accentColor.a))
            seam: root.cardLook === "cassette"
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

                opacity: root.presence * root.modeFade

                transform: [
                    Translate { y: root.breathAt(0) },
                    Matrix4x4 {
                        matrix: root.solidMatrix(Math.round(root.outerX), Math.round(root.outerY))
                    }
                ]

                look: modelData
                artwork: root.sampled ? root.sampleArt : root.lyrics.artworkUrl
                accent: root.sampled ? "transparent" : root.lyrics.accentColor
                palette: root.sampled ? root.samplePalette : root.lyrics.artworkPalette
                notesMove: root.words.cardNotesMove !== false
                hypnotic: root.words.cardHypnotic !== false
                festivalCover: root.words.cardFestivalCover !== undefined
                               ? String(root.words.cardFestivalCover) : "hills"
                radius: root.words.cardRadiusPx
                tint: root.words.cardTint
                bare: root.words.cardBare === true
                ledContrast: root.words.cardLedContrast === true
                unlitColour: root.words.cardUnlitColour !== undefined ? root.words.cardUnlitColour : "#ffb03d"
                unlitStrength: root.words.cardUnlitStrength !== undefined ? root.words.cardUnlitStrength : 0.07
                blend: root.words.cardBlend === true
                wallpaper: root.lyrics.wallpaperColor
                // The colour behind a picture is not seen, and says nothing.
                desktop: String(root.lyrics.wallpaperUrl) === "" ? root.lyrics.desktopColor : "transparent"
                wallLight: root.lyrics.backdropLightness
                song: root.lyrics
                colourChoice: root.words.cardColour !== undefined ? root.words.cardColour : "own"
                colourSource: root.words.cardColourFrom !== undefined ? root.words.cardColourFrom : "album"
                ownCustomColour: root.words.cardCustomColour !== undefined ? root.words.cardCustomColour : "#e2794f"
                pickedColour: root.words.cardPickedColour !== undefined ? root.words.cardPickedColour : "#e2794f"
                spinning: root.lyrics.playing && root.moving
                waiting: root.holding
                turned: root.solid

                title: root.lyrics.trackTitle
                artist: root.lyrics.trackArtist
                rhythm: root.lyrics.rhythm
                lineNumber: Math.max(0, root.lyrics.activeLineIndex + 1)
                lineCount: root.lyrics.lines.length
                moves: root.animationsEnabled && root.lyrics.reduceMotion !== true

                progress: root.played
            }
        }

        // The white a holo card goes between songs.
        Rectangle {
            x: Math.round(root.outerX)
            y: Math.round(root.outerY)
            width: Math.round(root.cardWidth)
            height: Math.round(root.cardHeight)
            radius: root.card !== null && root.card.corner !== undefined ? root.card.corner : 0
            visible: root.holo && root.blank > 0
            opacity: root.presence * root.modeFade * root.blank
            transform: Translate { y: root.breathAt(0) }

            gradient: Gradient {
                GradientStop { position: 0.0; color: "#ffffff" }
                GradientStop { position: 0.6; color: "#f6f5fa" }
                GradientStop { position: 1.0; color: "#ecebf2" }
            }
            border.color: Qt.rgba(0, 0, 0, 0.08)
            border.width: 1
        }

        // The song's name, between whatever is above and the words.
        Text {
            id: trackLine

            objectName: "trackLine"
            z: lit.sceneUnderTheWords ? 1 : 0

            x: root.boxX
            width: root.boxWidth
            y: root.boxY - height - root.recordGap

            // A card says what is playing itself.
            visible: root.showTrackLine && root.presence > 0 && !root.carded && !root.wordless
            opacity: root.presence * 0.85

            text: root.lyrics.trackArtist === ""
                  ? root.lyrics.trackTitle
                  : root.lyrics.trackTitle + " \u00b7 " + root.lyrics.trackArtist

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
            z: lit.sceneUnderTheWords ? 1 : 0

            x: root.boxX
            y: root.boxY
            width: root.boxWidth
            height: root.boxHeight

            // Not round the folded newspaper, which is the whole card and
            // whose shadow falls past it, nor round words with a light or a
            // shade of their own.
            clip: !(root.carded && (root.cardLook === "fold" || root.cardStyle.loose === true))
            visible: root.words.enabled && root.presence > 0 && !root.wordless
            // A holo card's words go with the white and come back with the
            // card.
            opacity: root.presence * root.modeFade * (root.holo ? 1 - root.blank : 1)

            // On the card, rising and sinking with it, and turned with it.
            transform: [
                Translate { y: root.breathAt(0) },
                Matrix4x4 { matrix: root.solidMatrix(root.boxX, root.boxY) },
                // As crooked as the card they are written on lies.
                Rotation {
                    origin.x: root.cardWidth / 2 - root.cardWords.x
                    origin.y: root.cardHeight / 2 - root.cardWords.y
                    angle: root.carded && root.cardStyle.turn !== undefined ? root.cardStyle.turn : 0
                }
            ]

            // On a board of lamps the words are lit on its lamps; behind glass
            // lit from inside, they glow.
            // On a card turned in space the words are drawn flat first and the
            // picture of them turned, so they stay inside the box: clipping
            // is not kept to a box seen in perspective.
            layer.enabled: root.carded && (root.cardStyle.effect === "dots" || root.cardStyle.effect === "glow"
                                           || root.cardStyle.printed !== undefined)
                           || root.solid
            layer.smooth: true
            layer.effect: !root.carded ? null
                          : root.cardStyle.printed !== undefined ? inkEffect
                          : root.cardStyle.effect === "glow" ? glowEffect
                          : root.cardStyle.effect === "dots" ? dotsEffect : null

            // Printed, they are as uneven as the rest of the card's print.
            Component {
                id: inkEffect

                ShaderEffect {
                    property var source
                    readonly property size size: Qt.size(width, height)
                    property real unit: root.shownWords.cardUnit !== undefined ? root.shownWords.cardUnit : 1
                    property real spread: root.cardStyle.printed !== undefined ? root.cardStyle.printed[0] : 0
                    property real wear: root.cardStyle.printed !== undefined ? root.cardStyle.printed[1] : 0
                    property real press: root.cardStyle.printed !== undefined ? root.cardStyle.printed[2] : 0

                    fragmentShader: "qrc:/lw/view/card_ink.frag.qsb"
                }
            }

            Component {
                id: dotsEffect

                DotMatrix {
                    pitch: CardSpecs.parts(root.cardLook, root.cardWidth, root.cardHeight).ledPitch
                    off: root.card !== null ? root.card.unlit : Qt.rgba(1.0, 0.69, 0.24, 0.07)
                    // Lit words standing out from the wallpaper as the board
                    // does: where the box is on the card, as shares of it.
                    against: root.card !== null ? root.card.against : 0
                    behind: root.card !== null && root.card.against > 0 ? root.card.behindLamps : source
                    within: {
                        if (root.card === null || root.card.width <= 0) {
                            return Qt.rect(0, 0, 1, 1);
                        }
                        void (root.boxX + root.boxY + root.boxWidth + root.boxHeight + root.card.x + root.card.y);
                        const at = box.mapToItem(root.card, 0, 0);
                        return Qt.rect(at.x / root.card.width, at.y / root.card.height,
                                       box.width / root.card.width, box.height / root.card.height);
                    }
                }
            }

            Component {
                id: glowEffect

                MultiEffect {
                    shadowEnabled: true
                    shadowColor: root.card !== null ? root.card.glowColour : "#7fe0ff"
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
                activeColor: root.carded ? root.cardInk : root.activeColor
                dress: root.carded ? root.cardLook : ""

                synced: root.synced
                animationsEnabled: root.animationsEnabled
                easingType: root.easingType

                fadesWords: root.fadesWords
                movesColumn: root.movesColumn
                scalesLines: root.scalesLines

                lineHeight: root.lineHeight
                rowHeight: root.rowHeight
                visibleLines: root.visibleLines

                ground: root.groundLayer
                card: root.carded ? root.card : null
            }
        }

        // And whatever goes in front of them, or of the card alone.
        SceneElements {
            anchors.fill: parent

            scene: root.style.scene
            artwork: root.lyrics.artworkUrl
            accent: root.lyrics.accentColor
            wallpaperColor: root.lyrics.wallpaperColor
            ground: ground
            floorY: root.floorY
            wordsBox: Qt.rect(root.boxX, root.boxY, root.boxWidth, root.boxHeight)
            songPlayed: root.playedNow
            wallLight: root.lyrics.backdropLightness
            wallpaperUrl: root.lyrics.wallpaperUrl
            desktopColor: root.lyrics.desktopColor
            behindTheWords: false
            drawScale: root.drawScale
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

