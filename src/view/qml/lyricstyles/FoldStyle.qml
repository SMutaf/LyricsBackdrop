import QtQuick

import lw.view
import ".."
import "linestyle.js" as LineStyle

// The folded newspaper card's words: the line printed as the headline inside
// a newspaper that folds shut and opens again.
//
// When a line starts, the sheet folds shut, bottom half up and then right
// half over, is picked up and dropped a little way off, and opens again
// with the new line inside. Shut, its front page shows. A pause in the
// singing leaves it shut until the next line.
//
// How it is drawn: the inside and the outside of the sheet are laid out once,
// at one size, and never seen themselves. The sheet is four quarter panels,
// and each shows its own part of those two pages through a texture of them.
// A fold is a panel turning on its crease in Qt's own perspective, and only
// one fold moves at a time, so every turn is an exact hinge and nothing
// needs a shader of ours. The whole sheet is then scaled to the box.
//
// It takes as long as the line gives it: the turn-over is fitted into a
// little over half of the time until the next line, and a line too quick
// for that is swapped in place with no fold at all. Where the renderer can
// draw no texture of an item, or nothing is being shown, the open page is
// shown as it is and the line changes on it. The fold is the whole of this
// card, so it moves even where the system asks for less movement, as a
// record on the vinyl card turns.
//
// Its edges: the sheet lies a little crooked and its halves turn in depth,
// and drawn straight to the screen their edges step from one row of pixels
// to the next. As the turned cards are, it is drawn at twice the size and
// smoothed down, so every edge comes out soft.
//
// Its shadow is the cards' own: a soft one as far as the card's Shadow
// setting asks, and, blended, a tight darker one where the paper meets the
// desktop, both in the wallpaper's own darkest tone. They are cast by the
// part of the sheet lying flat on the desktop. Blended, the room's light also falls on
// it from the top, and the red of its print is turned a little towards the
// wallpaper's hue.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null

    readonly property int index: root.lyrics ? root.lyrics.activeLineIndex : -1
    readonly property string currentText: root.lyrics && root.index >= 0
                                          && root.index < root.lyrics.lines.length
                                          ? root.lyrics.lines[root.index].trim() : ""

    readonly property bool folds: Renderer.allowed && root.host !== null && root.host.animationsEnabled

    // The card it is the words of, for blending with the desktop.
    readonly property Item card: root.host !== null && root.host.card !== undefined ? root.host.card : null
    readonly property bool blending: root.card !== null && root.card.blending === true

    readonly property color paper: root.host ? root.host.paperColor : "#f4f1ea"
    readonly property color ink: "#17130e"
    // The cover, which the card knows: it has one for a song without.
    readonly property url cover: root.card !== null ? root.card.artwork
                                 : root.lyrics      ? root.lyrics.artworkUrl
                                                    : ""

    readonly property color accent: {
        const own = root.host ? root.host.accentColor : "#e3120b";
        return root.blending ? root.card.harmonized(own) : own;
    }
    readonly property color shadowTone: root.blending ? root.card.shadowTone : "black"
    readonly property real shadowAmount: root.card !== null ? root.card.shadow : 0.6
    readonly property color roomLight: root.blending ? root.card.roomLight : "transparent"

    // The page is laid out at this size and scaled to the box.
    readonly property real pageW: 900
    readonly property real pageH: 580
    readonly property real qw: root.pageW / 2
    readonly property real qh: root.pageH / 2

    // The largest the sheet can be with room left to turn it a few degrees
    // and move it about.
    readonly property real fit: Math.max(0.05, Math.min(root.width * 0.86 / root.pageW,
                                                        root.height * 0.86 / root.pageH))
    readonly property real slackX: Math.max(0, (root.width - root.pageW * root.fit * 1.05) / 2)
    readonly property real slackY: Math.max(0, (root.height - root.pageH * root.fit * 1.08) / 2)

    // 0 open, 180 folded flat: the bottom half up over the top, then the
    // right half over the left.
    property real foldA: 0
    property real foldB: 0

    // Where on the table it lies, as shares of the room there is to move.
    property real spotX: 0
    property real spotY: 0
    property real tilt: -1.5
    property real lift: 0

    property string headline: ""
    // The line to come, printed under it; none for lyrics that do not say when
    // a line is sung.
    property string following: ""
    readonly property string today: Qt.formatDate(root.printedOn, "d MMMM")
    property date printedOn: new Date()
    readonly property string blackletter: Qt.fontFamilies().indexOf("Old English Text MT") >= 0
                                          ? "Old English Text MT" : "Playfair Display"

    // Sets the page.
    function setPage() {
        root.headline = root.currentText;
        const next = root.index + 1;
        root.following = root.lyrics && root.lyrics.hasSyncedLyrics === true && root.index >= 0
                         && next < root.lyrics.lines.length ? root.lyrics.lines[next].trim() : "";
        root.printedOn = new Date();
    }

    // The share of its full time there is for a turn-over, from the time
    // until the next line; and how fast it goes, which is as asked unless
    // there is less room than that.
    readonly property real room: {
        if (!root.lyrics) {
            return 1;
        }
        const gap = root.lyrics.activeLineEndMs - root.lyrics.activeLineStartMs;
        return gap <= 0 ? 100 : gap * 0.55 / 1960;
    }
    readonly property real asked: root.host ? root.host.wantedMs / root.host.usualMs : 1
    readonly property real pace: Math.max(0, Math.min(root.asked, root.room))

    // The line in plain words, unseen: the headline is a picture of a page,
    // and this is what a screen reader, or anything else looking for the
    // words, finds.
    Text {
        objectName: "lineLabel"
        width: root.width
        text: root.currentText
        opacity: 0
        elide: Text.ElideRight
    }

    onCurrentTextChanged: root.follow()
    Component.onCompleted: {
        if (root.currentText === "" || !root.folds) {
            root.setPage();
            root.foldA = root.folds && root.currentText === "" ? 180 : 0;
            root.foldB = root.foldA;
            return;
        }
        root.setPage();
        root.foldA = 180;
        root.foldB = 180;
        arrive.restart();
    }

    function follow() {
        if (!root.folds) {
            turnOver.stop();
            shut.stop();
            arrive.stop();
            root.setPage();
            root.foldA = 0;
            root.foldB = 0;
            root.lift = 0;
            return;
        }
        if (root.currentText === "") {
            turnOver.stop();
            arrive.stop();
            shut.restart();
            return;
        }
        if (root.room < 0.28) {
            // No time to fold: the words change on the open page.
            turnOver.stop();
            shut.stop();
            root.setPage();
            if (root.foldA > 0 || root.foldB > 0) {
                arrive.restart();
            }
            return;
        }
        shut.stop();
        arrive.stop();
        turnOver.restart();
    }

    function pickSpot() {
        root.spotX = (Math.random() - 0.5) * 1.6;
        root.spotY = (Math.random() - 0.5) * 1.6;
        root.tilt = (Math.random() - 0.5) * 5;
    }

    SequentialAnimation {
        id: turnOver

        NumberAnimation { target: root; property: "foldA"; to: 180; duration: 300 * root.pace; easing.type: Easing.InOutCubic }
        NumberAnimation { target: root; property: "foldB"; to: 180; duration: 260 * root.pace; easing.type: Easing.InOutCubic }
        NumberAnimation { target: root; property: "lift"; to: 1; duration: 160 * root.pace; easing.type: Easing.OutQuad }
        ScriptAction {
            script: {
                root.setPage();
                root.pickSpot();
            }
        }
        ParallelAnimation {
            NumberAnimation { target: root; property: "spotX"; duration: 340 * root.pace; easing.type: Easing.InOutQuad }
            NumberAnimation { target: root; property: "spotY"; duration: 340 * root.pace; easing.type: Easing.InOutQuad }
            NumberAnimation { target: root; property: "tilt"; duration: 340 * root.pace; easing.type: Easing.InOutQuad }
            NumberAnimation { target: root; property: "lift"; to: 0; duration: 340 * root.pace; easing.type: Easing.InQuad }
        }
        NumberAnimation { target: root; property: "foldB"; to: 0; duration: 380 * root.pace; easing.type: Easing.OutCubic }
        NumberAnimation { target: root; property: "foldA"; to: 0; duration: 520 * root.pace; easing.type: Easing.OutBack; easing.overshoot: 1.4 }
    }

    // Folded away while nobody sings.
    SequentialAnimation {
        id: shut
        NumberAnimation { target: root; property: "foldA"; to: 180; duration: 300 * root.asked; easing.type: Easing.InOutCubic }
        NumberAnimation { target: root; property: "foldB"; to: 180; duration: 260 * root.asked; easing.type: Easing.InOutCubic }
    }

    // Opened from shut.
    SequentialAnimation {
        id: arrive
        ScriptAction { script: root.setPage() }
        NumberAnimation { target: root; property: "foldB"; to: 0; duration: 420 * root.asked; easing.type: Easing.OutCubic }
        NumberAnimation { target: root; property: "foldA"; to: 0; duration: 560 * root.asked; easing.type: Easing.OutBack; easing.overshoot: 1.4 }
    }

    // Shades a panel turning edge-on to the light.
    function turnShade(angle) {
        return 0.38 * Math.abs(Math.sin(angle * Math.PI / 180));
    }

    // ---------------------------------------------------------------
    // The sheet
    // ---------------------------------------------------------------
    Item {
        id: table

        anchors.fill: parent
        layer.enabled: root.folds
        layer.smooth: true
        layer.mipmap: true
        layer.textureSize: Qt.size(Math.max(1, Math.ceil(table.width * Screen.devicePixelRatio * 2)),
                                   Math.max(1, Math.ceil(table.height * Screen.devicePixelRatio * 2)))

    Item {
        id: sheet

        width: root.pageW
        height: root.pageH
        x: (root.width - root.pageW) / 2 + root.spotX * root.slackX
        y: (root.height - root.pageH) / 2 + root.spotY * root.slackY - root.lift * root.pageH * root.fit * 0.06
        scale: root.fit * (1 + root.lift * 0.05)
        rotation: root.tilt

        // What is not folded away lies on the table and casts a shadow.
        Item {
            id: footprint
            width: root.qw * (1 + Math.max(0, Math.cos(root.foldB * Math.PI / 180)))
            height: root.qh * (1 + Math.max(0, Math.cos(root.foldA * Math.PI / 180)))
            // The cards' own shadow, made as LyricCard makes it, by the
            // paper lying flat. It is kept at the size of the whole sheet
            // and squeezed to the part still lying flat, since it cannot be
            // made again at every step of a fold. Lifted, it falls further
            // and pales.
            CardShadow {
                visible: root.folds
                width: root.pageW
                height: root.pageH
                transform: Scale {
                    xScale: footprint.width / root.pageW
                    yScale: footprint.height / root.pageH
                }
                y: root.lift * root.pageH * 0.04
                opacity: 1 - root.lift * 0.35
                alone: true
                tone: root.shadowTone
                amount: root.shadowAmount
                blending: root.blending
                basis: root.pageH
            }
            // Where nothing can be blurred, a plain soft shadow.
            SoftShadow {
                anchors.fill: parent
                visible: !root.folds
                tone: root.shadowTone
                strength: root.shadowAmount * 0.6
                spread: 0.06
                drop: 0.03
            }
        }

        InsidePage {
            id: insidePage
            width: root.pageW
            height: root.pageH
        }
        OutsidePage {
            id: outsidePage
            width: root.pageW
            height: root.pageH
            visible: root.folds
        }

        // Left half: the top quarter stays where it is.
        Panel {
            x: 0; y: 0
            width: root.qw; height: root.qh
            front: Qt.rect(0, 0, root.qw, root.qh)
            showFront: true
            // The right half falling over it shades it.
            shade: root.foldB > 0 && root.foldB < 180 ? 0.22 * Math.sin(root.foldB * Math.PI / 180) : 0
        }
        Panel {
            x: 0; y: root.qh
            row: 1
            width: root.qw; height: root.qh
            front: Qt.rect(0, root.qh, root.qw, root.qh)
            back: Qt.rect(0, root.qh, root.qw, root.qh)
            backFlip: 2
            showFront: root.foldA < 90
            shade: root.turnShade(root.foldA)
            transform: Rotation {
                // Seen from over the middle crease, as its other half is.
                origin.x: root.qw; origin.y: 0
                axis { x: 1; y: 0; z: 0 }
                angle: -root.foldA
            }
        }

        // Right half, turning on the middle crease.
        Item {
            x: root.qw; y: 0
            width: root.qw; height: root.pageH
            visible: root.folds
            transform: Rotation {
                origin.x: 0; origin.y: root.qh / 2
                axis { x: 0; y: 1; z: 0 }
                angle: root.foldB
            }

            Panel {
                x: 0; y: 0
                z: root.foldB > 90 ? 2 : 0
                width: root.qw; height: root.qh
                front: Qt.rect(root.qw, 0, root.qw, root.qh)
                back: Qt.rect(0, 0, root.qw, root.qh)
                backFlip: 1
                showFront: root.foldB < 90
                shade: root.turnShade(root.foldB)
            }
            Panel {
                x: 0; y: root.qh
                row: 1
                z: 1
                width: root.qw; height: root.qh
                front: Qt.rect(root.qw, root.qh, root.qw, root.qh)
                back: Qt.rect(root.qw, root.qh, root.qw, root.qh)
                backFlip: 2
                showFront: root.foldA < 90
                shade: Math.max(root.turnShade(root.foldA), root.turnShade(root.foldB))
                transform: Rotation {
                    origin.x: 0; origin.y: 0
                    axis { x: 1; y: 0; z: 0 }
                    angle: -root.foldA
                }
            }
        }

    }
    }

    // ---------------------------------------------------------------
    // Pieces
    // ---------------------------------------------------------------

    // A quarter of the sheet: its part of the inside page on the front, its
    // part of the outside page on the back. Where the page cannot be shown
    // through a texture it is not folded, and the page itself is seen.
    component Panel: Item {
        id: panel

        property rect front
        property rect back
        // 0 as is, 1 mirrored left to right, 2 upside down: what undoes the
        // turn that brings this back into view.
        property int backFlip: 0
        property bool showFront: true
        property real shade: 0
        // Which half of the sheet it is, top or bottom, for the room's
        // light falling from the top.
        property int row: 0

        // Sharp at the size the sheet is drawn, not the size it is laid out.
        readonly property size sharp: Qt.size(Math.ceil(panel.width * root.fit * Screen.devicePixelRatio * 2),
                                              Math.ceil(panel.height * root.fit * Screen.devicePixelRatio * 2))

        visible: root.folds

        ShaderEffectSource {
            anchors.fill: parent
            visible: panel.showFront
            sourceItem: root.folds ? insidePage : null
            hideSource: root.folds
            sourceRect: panel.front
            textureSize: panel.sharp
            smooth: true
        }
        ShaderEffectSource {
            anchors.fill: parent
            visible: !panel.showFront
            sourceItem: root.folds ? outsidePage : null
            hideSource: root.folds
            sourceRect: panel.back
            textureSize: panel.sharp
            smooth: true
            transform: Scale {
                origin.x: panel.width / 2
                origin.y: panel.height / 2
                xScale: panel.backFlip === 1 ? -1 : 1
                yScale: panel.backFlip === 2 ? -1 : 1
            }
        }
        // Blended: the paper dimmed to a dark room.
        Rectangle {
            anchors.fill: parent
            visible: root.blending && root.card.gloom > 0
            color: root.shadowTone
            opacity: root.blending ? 0.3 * root.card.gloom : 0
        }
        // And the room's light on it, falling from the top of the
        // sheet and fading down, and a little shade gathering at the foot.
        Rectangle {
            anchors.fill: parent
            visible: root.blending
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: panel.row === 0 ? Qt.rgba(root.roomLight.r, root.roomLight.g, root.roomLight.b, 0.24)
                                           : Qt.rgba(root.roomLight.r, root.roomLight.g, root.roomLight.b, 0.04)
                }
                GradientStop {
                    position: 1.0
                    color: panel.row === 0 ? Qt.rgba(root.roomLight.r, root.roomLight.g, root.roomLight.b, 0.06)
                                           : Qt.rgba(root.shadowTone.r, root.shadowTone.g, root.shadowTone.b, 0.12)
                }
            }
        }
        Rectangle {
            anchors.fill: parent
            color: "#000000"
            opacity: panel.shade
        }
    }

    // Printed: the ink's edges a little uneven and a speck missing here and
    // there. What cannot be drawn through a shader is printed clean.
    component Printed: Item {
        id: printed

        anchors.fill: parent
        layer.enabled: Renderer.allowed
        layer.smooth: true
        layer.textureSize: Qt.size(Math.max(1, Math.ceil(printed.width * root.fit * Screen.devicePixelRatio * 2)),
                                   Math.max(1, Math.ceil(printed.height * root.fit * Screen.devicePixelRatio * 2)))
        layer.effect: ShaderEffect {
            property var source
            readonly property size size: Qt.size(width, height)
            property real unit: 1
            property real spread: 0.8
            property real wear: 0.9
            property real press: 0

            fragmentShader: "qrc:/lw/view/card_ink.frag.qsb"
        }
    }

    component Newsprint: Item {
        id: newsprint

        property int seed: 7

        Rectangle {
            anchors.fill: parent
            color: root.paper
        }
        CardPaper {
            anchors.fill: parent
            visible: Renderer.allowed
            seed: newsprint.seed
            base: root.paper
            clouds: 7
            grain: 7
            fibres: 90
            edge: 0.1
        }
    }

    component Rule: Rectangle {
        x: 38
        width: root.pageW - 76
        height: 1
        color: root.ink
    }

    component Crease: Rectangle {
        id: crease

        property bool upright: false

        gradient: Gradient {
            orientation: crease.upright ? Gradient.Horizontal : Gradient.Vertical
            GradientStop { position: 0.0; color: Qt.rgba(0.24, 0.18, 0.08, 0) }
            GradientStop { position: 0.45; color: Qt.rgba(0.24, 0.18, 0.08, 0.24) }
            GradientStop { position: 0.56; color: Qt.rgba(1, 1, 1, 0.42) }
            GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0) }
        }
    }

    // How the paper lies once it has been folded and opened out: each quarter
    // catches the light its own way, and the creases stay.
    component Creased: Item {
        id: creased

        anchors.fill: parent

        CardSheen {
            width: root.qw
            height: root.qh
            degrees: 115
            stops: Qt.vector4d(0, 0.6, 1, 1)
            c0: Qt.rgba(1, 1, 1, 0.16)
            c1: Qt.rgba(1, 1, 1, 0)
            c2: Qt.rgba(0.24, 0.18, 0.08, 0.08)
        }
        CardSheen {
            x: root.qw
            width: root.qw
            height: root.qh
            degrees: 90
            stops: Qt.vector4d(0, 0.14, 1, 1)
            c0: Qt.rgba(1, 1, 1, 0.06)
            c1: Qt.rgba(1, 1, 1, 0)
            c2: Qt.rgba(0.24, 0.18, 0.08, 0.08)
        }
        CardSheen {
            y: root.qh
            width: root.qw
            height: root.qh
            c0: Qt.rgba(0.24, 0.18, 0.08, 0.02)
            c1: Qt.rgba(0.24, 0.18, 0.08, 0.13)
        }
        CardSheen {
            y: root.qh
            width: root.qw
            height: root.qh
            degrees: 90
            stops: Qt.vector4d(0.8, 1, 1, 1)
            c0: Qt.rgba(0.24, 0.18, 0.08, 0)
            c1: Qt.rgba(0.24, 0.18, 0.08, 0.12)
        }
        CardSheen {
            x: root.qw
            y: root.qh
            width: root.qw
            height: root.qh
            c0: Qt.rgba(0.24, 0.18, 0.08, 0.05)
            c1: Qt.rgba(0.24, 0.18, 0.08, 0.17)
        }
        CardSheen {
            x: root.qw
            y: root.qh
            width: root.qw
            height: root.qh
            degrees: 90
            stops: Qt.vector4d(0, 0.12, 1, 1)
            c0: Qt.rgba(1, 1, 1, 0.12)
            c1: Qt.rgba(1, 1, 1, 0)
        }

        Crease {
            y: root.qh - 5
            width: root.pageW
            height: 10
        }
        Crease {
            upright: true
            x: root.qw - 5
            width: 10
            height: root.pageH
        }
    }

    // The page the line is printed on.
    component InsidePage: Item {
        id: page

        Newsprint {
            anchors.fill: parent
            seed: 41
        }

        // The cover, as newsprint prints a photograph.
        CardPrint {
            x: 38
            y: 354
            width: 256
            height: 190
            visible: Renderer.allowed
            art: root.cover
            colour: root.accent
            cropX: 0.08
            cropY: 0.18
            cropWide: 0.84
            fine: Math.max(1, root.fit * 2)
            way: "dots"
            pitch: 3.6
            hard: 1.1
            middle: 0.36
            ink: root.ink
        }

        Printed {
            CardType {
                x: 38
                width: 400
                down: 28
                tall: 30
                size: 18
                spaced: 0.03
                text: "Late edition"
                color: root.accent
                font.family: "Oswald"
                font.weight: Font.DemiBold
            }
            CardType {
                x: 462
                width: 400
                down: 28
                tall: 30
                size: 18
                spaced: 0.03
                horizontalAlignment: Text.AlignRight
                text: root.today
                color: root.ink
                font.family: "Oswald"
                font.weight: Font.DemiBold
            }
            Rule { y: 64; height: 4 }
            Rule { y: 71 }

            // The line, set as the headline.
            Text {
                id: headlineText

                x: 38
                y: 82
                width: root.pageW - 76
                height: 242
                text: root.headline
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
                font.pixelSize: headlineSize.size
                font.family: "Abril Fatface"
                font.letterSpacing: -0.012 * headlineSize.size
                lineHeight: 0.77
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: root.ink
            }
            FontMetrics {
                id: headlineSize

                font.family: "Abril Fatface"
                font.pixelSize: 75

                readonly property int size: {
                    void (headlineSize.height);
                    return LineStyle.fitSize(headlineSize, root.headline, 75,
                                             { width: headlineText.width, height: headlineText.height, rows: 3,
                                               lineHeight: 0.77, smallest: 30 });
                }
            }

            Rule { y: 332 }

            CardType {
                x: 326
                width: 536
                down: 344
                tall: 38
                size: 24
                text: {
                    const artist = root.lyrics ? root.lyrics.trackArtist : "";
                    const title = root.lyrics ? root.lyrics.trackTitle : "";
                    return artist !== "" && title !== "" ? artist + ", from \u201c" + title + "\u201d"
                                                         : artist !== "" ? artist : title;
                }
                color: "#4c443a"
                font.family: "Playfair Display"
                font.italic: true
            }
            Text {
                x: 326
                y: 392
                width: 536
                height: 152
                text: root.following
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: 3
                elide: Text.ElideRight
                fontSizeMode: Text.Fit
                minimumPixelSize: 26
                font.pixelSize: 39
                font.family: "Playfair Display"
                font.weight: Font.Medium
                font.letterSpacing: -0.4
                lineHeight: 0.84
                color: "#4c443a"
            }
        }

        Creased {
            visible: Renderer.allowed
        }
    }

    // The outside of the sheet: its front page. The top left quarter is
    // what shows while it is shut, the bottom half while it is half open.
    component OutsidePage: Item {
        id: outside

        readonly property string title: root.lyrics ? root.lyrics.trackTitle : ""
        readonly property string artist: root.lyrics ? root.lyrics.trackArtist : ""
        readonly property string small: root.lyrics ? root.lyrics.lines.slice(0, 40).join(" ") : ""

        Newsprint {
            anchors.fill: parent
            seed: 23
        }

        CardPrint {
            x: 38
            y: root.qh + 28
            width: 230
            height: 230
            visible: Renderer.allowed
            art: root.cover
            colour: root.accent
            fine: Math.max(1, root.fit * 2)
            way: "dots"
            pitch: 3.6
            hard: 1.1
            middle: 0.36
            ink: root.ink
        }

        Printed {
            CardType {
                x: 26
                width: root.qw - 52
                down: 22
                tall: 74
                size: root.blackletter === "Playfair Display" ? 42 : 51
                horizontalAlignment: Text.AlignHCenter
                text: "The Evening Chorus"
                color: root.ink
                font.family: root.blackletter
                font.weight: root.blackletter === "Playfair Display" ? Font.Black : Font.Normal
            }
            Rectangle { x: 26; y: 98; width: root.qw - 52; height: 1; color: root.ink }
            CardType {
                x: 26
                width: 200
                down: 99
                tall: 27
                size: 15
                text: root.today
                color: root.ink
                font.family: "Georgia"
            }
            CardType {
                x: root.qw - 226
                width: 200
                down: 99
                tall: 27
                size: 15
                horizontalAlignment: Text.AlignRight
                text: "Late edition"
                color: root.ink
                font.family: "Georgia"
            }
            Rectangle { x: 26; y: 127; width: root.qw - 52; height: 3; color: root.ink }
            Text {
                x: 26
                y: 138
                width: root.qw - 52
                height: outside.artist !== "" ? 102 : 130
                text: outside.title
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                fontSizeMode: Text.Fit
                minimumPixelSize: 22
                font.pixelSize: 50
                font.family: "Abril Fatface"
                lineHeight: 0.77
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: root.ink
            }
            CardType {
                x: 26
                width: root.qw - 52
                down: 244
                tall: 30
                size: 20
                horizontalAlignment: Text.AlignHCenter
                text: outside.artist !== "" ? "By " + outside.artist : ""
                color: root.ink
                font.family: "Georgia"
                font.italic: true
            }

            Repeater {
                model: 3

                Text {
                    required property int index

                    x: 290 + index * 194
                    y: root.qh + 24
                    width: 180
                    height: 238
                    text: outside.small.slice(index * 330) + " " + outside.small
                    textFormat: Text.PlainText
                    wrapMode: Text.Wrap
                    elide: Text.ElideRight
                    maximumLineCount: 13
                    font.family: "Georgia"
                    font.pixelSize: 15
                    color: root.ink
                }
            }
        }
    }
}
