import QtQuick
import QtQuick.Shapes

import "card_specs.js" as Specs

// Cyberpunk: near black with the cover faint behind scanlines, a neon frame
// with its corners cut, a header strip, the song's name split into pink and
// cyan as if the signal were breaking up, the words in white, and at the
// foot the cover small, what is playing and a level meter that moves while
// the song does.
Item {
    id: look

    property Item card
    readonly property var p: look.card !== null ? look.card.parts : Specs.parts("", look.width, look.height)
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real inner: look.p.frame + look.w * 0.05

    readonly property color cyan: look.card !== null ? look.card.keyed("#00e5ff", false) : "#00e5ff"
    readonly property color pink: "#ff2a6d"
    readonly property color green: "#05ffa1"

    Rectangle {
        anchors.fill: parent
        color: "#07080c"
    }

    CardCover {
        anchors.fill: parent
        opacity: 0.28

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#333"
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.rgba(0.02, 0.02, 0.05, 0.55) }
            GradientStop { position: 1.0; color: Qt.rgba(0.02, 0.02, 0.05, 0.92) }
        }
    }

    // Scanlines.
    Repeater {
        model: Math.floor(look.h / 4)

        Rectangle {
            required property int index

            y: index * 4
            width: look.w
            height: 1
            color: Qt.rgba(1, 1, 1, 0.03)
        }
    }

    // The frame, twice: once wide and faint for the glow, once sharp.
    Repeater {
        model: [{ wide: 4.0, alpha: 0.22 }, { wide: 1.0, alpha: 1.0 }]

        Shape {
            required property var modelData

            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                readonly property real f: look.p.frame
                readonly property real c: look.p.cut * 0.7

                strokeWidth: Math.max(1.5, look.w * 0.005) * modelData.wide
                strokeColor: Qt.rgba(look.cyan.r, look.cyan.g, look.cyan.b, modelData.alpha)
                fillColor: "transparent"
                joinStyle: ShapePath.MiterJoin

                startX: look.p.frame
                startY: look.p.frame

                PathLine { x: look.w - look.p.frame - look.p.cut * 0.7; y: look.p.frame }
                PathLine { x: look.w - look.p.frame; y: look.p.frame + look.p.cut * 0.7 }
                PathLine { x: look.w - look.p.frame; y: look.h - look.p.frame }
                PathLine { x: look.p.frame + look.p.cut * 0.7; y: look.h - look.p.frame }
                PathLine { x: look.p.frame; y: look.h - look.p.frame - look.p.cut * 0.7 }
                PathLine { x: look.p.frame; y: look.p.frame }
            }
        }
    }

    // Pink brackets on the two square corners.
    Rectangle { x: look.p.frame - 2; y: look.p.frame - 2; width: look.w * 0.09; height: 3; color: look.pink }
    Rectangle { x: look.p.frame - 2; y: look.p.frame - 2; width: 3; height: look.w * 0.09; color: look.pink }
    Rectangle { x: look.w - look.p.frame - look.w * 0.09 + 2; y: look.h - look.p.frame - 1; width: look.w * 0.09; height: 3; color: look.pink }
    Rectangle { x: look.w - look.p.frame - 1; y: look.h - look.p.frame - look.w * 0.09 + 2; width: 3; height: look.w * 0.09; color: look.pink }

    // The header strip.
    Rectangle {
        id: header

        x: look.inner
        y: look.p.frame + look.w * 0.04
        width: look.w - look.inner * 2 - look.p.cut * 0.4
        height: look.p.cyberHead * 0.72
        color: "#0c1219"
        border.width: 1
        border.color: Qt.rgba(0, 0.9, 1, 0.25)

        Rectangle {
            id: dot

            x: header.height * 0.35
            anchors.verticalCenter: parent.verticalCenter
            width: header.height * 0.28
            height: width
            radius: width / 2
            color: look.playing ? look.green : "#3a4450"

            SequentialAnimation on opacity {
                running: look.playing
                loops: Animation.Infinite
                NumberAnimation { to: 0.25; duration: 600 }
                NumberAnimation { to: 1.0; duration: 600 }
                onRunningChanged: if (!running) dot.opacity = 1
            }
        }

        Text {
            anchors.left: dot.right
            anchors.leftMargin: header.height * 0.3
            anchors.verticalCenter: parent.verticalCenter
            text: look.playing ? "LIVE // SIGNAL" : "HOLD // SIGNAL"
            color: look.green
            font.family: "Consolas"
            font.bold: true
            font.pixelSize: Math.max(7, Math.round(header.height * 0.42))
            font.letterSpacing: (Math.max(7, Math.round(header.height * 0.42))) * 0.15
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: header.height * 0.3
            anchors.verticalCenter: parent.verticalCenter
            spacing: header.height * 0.15

            Rectangle { width: header.height * 0.3; height: width; color: look.pink }
            Rectangle { width: header.height * 0.3; height: width; color: look.cyan }
        }
    }

    // The song's name, breaking up.
    Item {
        id: titleBox

        x: look.inner
        y: header.y + header.height + look.w * 0.045
        width: look.w - look.inner * 2
        height: look.p.cyberTitle

        Repeater {
            model: [{ c: look.pink, dx: 2, dy: 1, a: 0.8 },
                    { c: look.cyan, dx: -2, dy: -1, a: 0.8 },
                    { c: "#ffffff", dx: 0, dy: 0, a: 1.0 }]

            Text {
                required property var modelData

                x: modelData.dx
                y: modelData.dy
                width: titleBox.width
                text: look.card !== null ? look.card.title : ""
                color: modelData.c
                opacity: modelData.a
                elide: Text.ElideRight
                font.family: "Bahnschrift"
                font.weight: Font.Black
                font.pixelSize: Math.round(look.p.font * 1.35)
            }
        }
    }

    Text {
        x: look.inner
        y: titleBox.y + titleBox.height + look.w * 0.004
        width: look.w - look.inner * 2
        text: "// " + (look.card !== null ? look.card.artist.toUpperCase() : "")
        color: "#7d8aa0"
        elide: Text.ElideRight
        font.family: "Consolas"
        font.pixelSize: Math.round(look.p.font * 0.68)
    }

    // The foot.
    Item {
        id: foot

        x: look.inner
        y: look.h - look.p.frame - look.p.cyberFoot
        width: look.w - look.inner * 2 - look.p.cut * 0.3
        height: look.p.cyberFoot - look.w * 0.04

        Rectangle {
            width: parent.width
            height: 1
            color: Qt.rgba(0, 0.9, 1, 0.3)
        }

        Rectangle {
            width: parent.width * Math.max(0, Math.min(1, look.card !== null ? look.card.progress : 0))
            height: 2
            color: look.pink

            Behavior on width {
                NumberAnimation { duration: 400; easing.type: Easing.OutCubic }
            }
        }

        Rectangle {
            id: thumbFrame

            y: look.w * 0.035
            width: foot.height - look.w * 0.035
            height: width
            color: "transparent"
            border.width: 1
            border.color: look.cyan

            CardCover {
                anchors.fill: parent
                anchors.margins: 2

                art: look.card !== null ? look.card.artwork : ""
                colour: look.card !== null ? look.card.base : "#333"
            }
        }

        Column {
            anchors.left: thumbFrame.right
            anchors.leftMargin: look.w * 0.035
            anchors.right: meter.left
            anchors.rightMargin: look.w * 0.03
            anchors.verticalCenter: thumbFrame.verticalCenter
            spacing: look.w * 0.006

            Text {
                text: look.playing ? "NOW_PLAYING" : "PAUSED"
                color: look.green
                font.family: "Consolas"
                font.pixelSize: Math.max(7, Math.round(look.w * 0.026))
            }

            Text {
                width: parent.width
                text: look.card !== null ? look.card.artist : ""
                color: "#ffffff"
                elide: Text.ElideRight
                font.family: "Bahnschrift"
                font.weight: Font.Bold
                font.pixelSize: Math.round(look.w * 0.034)
            }
        }

        // The level meter: six bands of the music, the lows on the left and
        // the highs on the right, quick up and slower down.
        Row {
            id: meter

            readonly property bool hearing: look.playing && look.card !== null
                                            && look.card.rhythm !== null && look.card.rhythm.active
            property var levels: [0, 0, 0, 0, 0, 0]

            anchors.right: parent.right
            anchors.bottom: thumbFrame.bottom
            height: thumbFrame.height * 0.8
            spacing: look.w * 0.01

            Connections {
                target: look.card !== null ? look.card.rhythm : null
                enabled: meter.hearing
                function onChanged() {
                    const bins = look.card.rhythm.bins;
                    const out = [];
                    for (let i = 0; i < 6; ++i) {
                        let level = 0;
                        if (bins.length > 0) {
                            const from = Math.floor(Math.pow(i / 6, 1.5) * bins.length);
                            const to = Math.max(from + 1, Math.floor(Math.pow((i + 1) / 6, 1.5) * bins.length));
                            for (let b = from; b < Math.min(to, bins.length); ++b) {
                                level = Math.max(level, bins[b]);
                            }
                        }
                        const was = meter.levels[i];
                        // Up at once, down at a fifth of the way a frame.
                        out.push(level > was ? level : was + (level - was) * 0.2);
                    }
                    meter.levels = out;
                }
            }

            onHearingChanged: if (!hearing) meter.levels = [0, 0, 0, 0, 0, 0]

            Repeater {
                model: 6

                Rectangle {
                    required property int index

                    anchors.bottom: parent.bottom
                    width: look.w * 0.014
                    height: meter.height * (0.12 + 0.88 * Math.min(1, meter.levels[index] * 1.1))
                    color: index < 4 ? look.cyan : look.pink

                    Behavior on height {
                        NumberAnimation { duration: 80 }
                    }
                }
            }
        }
    }
}
