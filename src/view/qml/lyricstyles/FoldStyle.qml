import QtQuick

import lw.view
import ".."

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
    readonly property color ink: "#16130f"
    readonly property color accent: {
        const own = root.host ? root.host.accentColor : "#e3120b";
        return root.blending ? root.card.harmonized(own) : own;
    }
    readonly property color shadowTone: root.blending ? root.card.shadowTone : "black"
    readonly property real shadowAmount: root.card !== null ? root.card.shadow : 0.6
    readonly property color roomLight: root.blending ? root.card.roomLight : "transparent"

    // The page is laid out at this size and scaled to the box.
    readonly property real pageW: 620
    readonly property real pageH: 400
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
            root.headline = root.currentText;
            root.foldA = root.folds && root.currentText === "" ? 180 : 0;
            root.foldB = root.foldA;
            return;
        }
        root.headline = root.currentText;
        root.foldA = 180;
        root.foldB = 180;
        arrive.restart();
    }

    function follow() {
        if (!root.folds) {
            turnOver.stop();
            shut.stop();
            arrive.stop();
            root.headline = root.currentText;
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
            root.headline = root.currentText;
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
                root.headline = root.currentText;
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
        ScriptAction { script: root.headline = root.currentText }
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
                origin.x: root.qw / 2; origin.y: 0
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
                    origin.x: root.qw / 2; origin.y: 0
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
        // Blended: the room's light on it, falling from the top of the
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

    // Newsprint: the paper's colour, a fine grain, yellowing at the edges.
    component Newsprint: Item {
        id: newsprint
        property int seed: 7

        Rectangle { anchors.fill: parent; color: root.paper }
        Canvas {
            anchors.fill: parent
            renderStrategy: Canvas.Cooperative
            onPaint: {
                const ctx = getContext("2d");
                ctx.reset();
                let s = newsprint.seed;
                const next = function () { s = (s * 16807) % 2147483647; return s / 2147483647; };
                for (let i = 0; i < 5200; ++i) {
                    const dark = next() < 0.7;
                    ctx.fillStyle = dark ? "rgba(70,55,30," + (0.05 + next() * 0.10) + ")"
                                         : "rgba(255,255,245," + (0.10 + next() * 0.15) + ")";
                    ctx.fillRect(next() * width, next() * height, 1 + next() * 1.2, 1 + next() * 1.2);
                }
            }
        }
        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: 10
            border.color: Qt.rgba(0.55, 0.45, 0.25, 0.10)
        }
    }

    // Grey bars where the small print would be.
    component FillerColumn: Column {
        id: column
        property int rows: 8
        property int seed: 1
        spacing: 4
        Repeater {
            model: column.rows
            Rectangle {
                required property int index
                height: 2.4
                width: column.width * (index === column.rows - 1 ? 0.45
                                       : 0.82 + 0.18 * Math.abs(Math.sin((index + 1) * (column.seed + 3.1))))
                color: root.ink
                opacity: 0.4
            }
        }
    }

    // The page the line is printed on.
    component InsidePage: Item {
        id: page

        Newsprint { anchors.fill: parent; seed: 11 }

        Text {
            x: 26; y: 16
            text: "LATE EDITION"
            font.family: "Oswald"; font.pixelSize: 11; font.letterSpacing: 2.5
            color: root.accent
        }
        Text {
            anchors.right: parent.right; anchors.rightMargin: 26; y: 16
            text: "PAGE 7  ·  MUSIC"
            font.family: "Oswald"; font.pixelSize: 11; font.letterSpacing: 2.5
            color: root.ink
        }
        Rectangle { x: 24; y: 36; width: parent.width - 48; height: 2; color: root.ink }
        Rectangle { x: 24; y: 40; width: parent.width - 48; height: 1.4; color: root.ink }

        // The line, set as the headline.
        Text {
            x: 34; y: 58
            width: parent.width - 68
            height: 190
            text: root.headline
            wrapMode: Text.Wrap
            maximumLineCount: 3
            fontSizeMode: Text.Fit
            minimumPixelSize: 8
            font.pixelSize: 64
            font.family: "Abril Fatface"
            lineHeight: 0.92
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: root.ink
        }

        Text {
            x: 34; y: 252
            width: parent.width - 68
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            visible: text !== ""
            text: {
                const artist = root.lyrics ? root.lyrics.trackArtist : "";
                const title = root.lyrics ? root.lyrics.trackTitle : "";
                if (artist !== "" && title !== "") {
                    return "— " + artist + ", from “" + title + "”";
                }
                return artist !== "" ? "— " + artist : title;
            }
            font.family: "Playfair Display"; font.italic: true; font.pixelSize: 15
            color: root.ink
            opacity: 0.8
        }
        Rectangle { x: 24; y: 286; width: parent.width - 48; height: 1.4; color: root.ink }

        Row {
            x: 24; y: 300
            spacing: 16
            Repeater {
                model: 4
                FillerColumn {
                    required property int index
                    width: (page.width - 48 - 3 * 16) / 4
                    rows: 10
                    seed: index * 7 + 2
                }
            }
        }

        // The paper remembers where it was folded.
        Rectangle { x: parent.width / 2 - 1; y: 0; width: 2; height: parent.height; color: "#000000"; opacity: 0.07 }
        Rectangle { x: parent.width / 2 + 1; y: 0; width: 1; height: parent.height; color: "#ffffff"; opacity: 0.25 }
        Rectangle { x: 0; y: parent.height / 2 - 1; width: parent.width; height: 2; color: "#000000"; opacity: 0.07 }
        Rectangle { x: 0; y: parent.height / 2 + 1; width: parent.width; height: 1; color: "#ffffff"; opacity: 0.25 }
    }

    // The outside of the sheet: its front page. The top left quarter is
    // what shows while it is shut, the bottom half while it is half open.
    component OutsidePage: Item {
        id: outside
        readonly property real qw: width / 2
        readonly property real qh: height / 2

        Newsprint { anchors.fill: parent; seed: 23 }

        Text {
            x: 0; y: 22; width: outside.qw
            horizontalAlignment: Text.AlignHCenter
            text: "The Evening\nVerse"
            font.family: "Playfair Display"; font.weight: Font.Black; font.pixelSize: 40
            lineHeight: 0.85
            color: root.ink
        }
        Rectangle { x: 18; y: 118; width: outside.qw - 36; height: 2; color: root.ink }
        Text {
            x: 18; y: 124; width: outside.qw - 36
            horizontalAlignment: Text.AlignHCenter
            text: "No. 1247          LATE EDITION          10¢"
            font.family: "Oswald"; font.pixelSize: 10; font.letterSpacing: 1.5
            color: root.ink
        }
        Rectangle { x: 18; y: 142; width: outside.qw - 36; height: 1.4; color: root.ink }
        FillerColumn { x: 18; y: 154; width: outside.qw - 36; rows: 6; seed: 5 }

        Text {
            x: 22; y: outside.qh + 18; width: outside.width - 44
            elide: Text.ElideRight
            text: "CITY SINGS ALONG AS NIGHT FALLS"
            font.family: "Oswald"; font.weight: Font.Bold; font.pixelSize: 26
            color: root.ink
        }
        Rectangle {
            x: 22; y: outside.qh + 60; width: 150; height: 104
            color: Qt.darker(root.paper, 1.12)
            border.color: root.ink; border.width: 1
            // A photograph as newsprint prints one, in dots.
            Grid {
                anchors.fill: parent; anchors.margins: 6
                columns: 23; spacing: 2
                clip: true
                Repeater {
                    model: 23 * 15
                    Rectangle {
                        required property int index
                        readonly property real v: 0.5 + 0.5 * Math.sin(index * 0.37) * Math.cos(index * 0.11)
                        width: 2 + v * 2.2; height: width; radius: width / 2
                        color: root.ink; opacity: 0.7
                    }
                }
            }
        }
        Row {
            x: 190; y: outside.qh + 62; spacing: 14
            Repeater {
                model: 3
                FillerColumn {
                    required property int index
                    width: (outside.width - 190 - 22 - 2 * 14) / 3
                    rows: 14
                    seed: index * 3 + 9
                }
            }
        }
    }
}
