import QtQuick

// The lyrics as they appear on the wallpaper.
//
// It reads one object and nothing else, and every number it draws with comes
// from the theme on that object. That is what keeps this file working whether
// the application is in this process or at the other end of a socket, and
// what makes a new theme a file rather than a change here.
//
// Nothing animates between one line and the next. A scroll runs for the
// duration the theme asks for and then everything stands still, which is what
// lets the application sit on a desktop all day without costing anything.
Item {
    id: root

    required property var lyrics

    readonly property var theme: lyrics.theme

    // Everything stops when the desktop is covered or the user has hidden the
    // lyrics. Animating what nobody can see is the one thing this application
    // must never spend a frame on.
    readonly property bool animationsEnabled: lyrics.desktopVisible && lyrics.lyricsVisible

    readonly property bool showLyrics: lyrics.lyricsVisible
                                       && lyrics.hasLyrics
                                       && lyrics.connected
                                       && (lyrics.playing || lyrics.paused)

    // How present the lyrics are: gone when nothing is playing, a little
    // stepped back when paused, full when playing.
    property real presence: !showLyrics ? 0.0 : (lyrics.paused ? theme.pausedOpacity : 1.0)

    Behavior on presence {
        enabled: root.animationsEnabled && root.theme.fadeDurationMs > 0
        NumberAnimation {
            duration: root.theme.fadeDurationMs
            easing.type: Easing.OutCubic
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
    // dark. It covers the text column only, so the wallpaper is still the
    // wallpaper, and it fades at both ends so it has no visible edge.
    Rectangle {
        id: scrim

        x: textColumn.x - root.theme.sideMarginPx / 2
        width: textColumn.width + root.theme.sideMarginPx
        anchors.top: parent.top
        anchors.bottom: parent.bottom

        visible: root.theme.scrimOpacity > 0 && root.presence > 0
        opacity: root.theme.scrimOpacity * root.presence

        gradient: Gradient {
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 0.3; color: root.theme.scrimColor }
            GradientStop { position: 0.7; color: root.theme.scrimColor }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    // Lines that leave this band are clipped rather than drawn across the
    // rest of the desktop.
    Item {
        id: viewport

        anchors.fill: parent
        clip: true
        opacity: root.presence
        visible: opacity > 0

        Item {
            id: textColumn

            // Kept to a fraction of the width: lyrics stretched across an
            // ultrawide screen cannot be read.
            width: Math.min(parent.width - root.theme.sideMarginPx * 2,
                            parent.width * root.theme.maxWidthFraction)

            x: {
                if (root.theme.horizontalAlignment === "left") {
                    return root.theme.sideMarginPx;
                }
                if (root.theme.horizontalAlignment === "right") {
                    return parent.width - width - root.theme.sideMarginPx;
                }
                return (parent.width - width) / 2;
            }

            height: root.lyrics.hasSyncedLyrics ? syncedLines.height : plainLyrics.height

            // The active line is held at the anchor and the column moves
            // behind it. That is what makes the current line stay where the
            // eye already is while the words travel.
            y: {
                const anchorY = viewport.height * root.theme.verticalAnchor;
                if (!root.lyrics.hasSyncedLyrics) {
                    return anchorY - height / 2;
                }

                const active = syncedLines.activeItem;
                if (!active) {
                    return anchorY;
                }
                return anchorY - active.y - active.height / 2;
            }

            Behavior on y {
                enabled: root.animationsEnabled && root.theme.animationDurationMs > 0
                NumberAnimation {
                    duration: root.theme.animationDurationMs
                    easing.type: Easing.OutCubic
                }
            }

            Column {
                id: syncedLines

                width: parent.width
                spacing: root.theme.lineSpacingPx
                visible: root.lyrics.hasSyncedLyrics

                // Before the first timestamp there is no current line, so the
                // first line leads and the song appears to be about to start.
                readonly property int activeIndex: Math.max(root.lyrics.activeLineIndex, 0)
                readonly property var activeItem: repeater.count > 0
                                                  ? repeater.itemAt(Math.min(activeIndex,
                                                                             repeater.count - 1))
                                                  : null

                Repeater {
                    id: repeater

                    model: root.lyrics.hasSyncedLyrics ? root.lyrics.lines : []

                    delegate: LyricsLine {
                        required property string modelData
                        required property int index

                        lineText: modelData
                        distance: index - syncedLines.activeIndex
                        theme: root.theme
                        animationsEnabled: root.animationsEnabled
                    }
                }
            }

            // Lyrics without timestamps do not scroll: there is no current
            // line to follow, so they are shown as a block.
            Text {
                id: plainLyrics

                width: parent.width
                visible: root.lyrics.hasLyrics && !root.lyrics.hasSyncedLyrics

                text: root.lyrics.plainText
                color: root.theme.activeLineColor

                font.family: root.theme.fontFamily === ""
                             ? Qt.application.font.family
                             : root.theme.fontFamily
                font.pixelSize: root.theme.fontSizePx
                font.weight: root.theme.fontWeight

                horizontalAlignment: root.theme.horizontalAlignment === "left"
                                     ? Text.AlignLeft
                                     : (root.theme.horizontalAlignment === "right"
                                        ? Text.AlignRight : Text.AlignHCenter)
                wrapMode: Text.WordWrap
                lineHeight: 1.3
            }
        }
    }

    StatusOverlay {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: root.theme.sideMarginPx / 2

        lyrics: root.lyrics
        theme: root.theme
        animationsEnabled: root.animationsEnabled
    }
}
