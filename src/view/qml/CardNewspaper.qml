import QtQuick

import "card_specs.js" as Specs

// The front page of an evening paper on newsprint.
//
// A masthead in blackletter where the system has one, between a heavy rule
// and a light one; the edition, the date and the price on a ruled strip;
// the song's name as the headline and the singer as the byline. The cover is
// printed the way newsprint prints a photograph, in one ink in dots on a
// turned grid, with a caption under it; beside it a column on what is
// playing. Across the foot, between rules, the words are set as the pull
// quote, with a great quotation mark beside them.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property string title: look.card !== null ? look.card.title : ""
    readonly property string artist: look.card !== null ? look.card.artist : ""
    readonly property color ink: "#1a1814"
    readonly property color paper: "#ece6d6"

    readonly property string masthead: Qt.fontFamilies().indexOf("Old English Text MT") >= 0
                                       ? "Old English Text MT" : "Georgia"

    // An issue number and a page for the song, the same each time.
    readonly property int issue: {
        let n = 11;
        for (let i = 0; i < look.title.length; ++i) {
            n = (n * 31 + look.title.charCodeAt(i)) % 9973;
        }
        return n + 1;
    }

    property date now: new Date()

    Timer {
        interval: 60000
        running: true
        repeat: true
        onTriggered: look.now = new Date()
    }

    Rectangle {
        anchors.fill: parent
        color: look.paper
    }

    // Newsprint yellows at the edges first.
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0.55, 0.45, 0.25, 0.12) }
            GradientStop { position: 0.1; color: "transparent" }
            GradientStop { position: 0.9; color: "transparent" }
            GradientStop { position: 1.0; color: Qt.rgba(0.55, 0.45, 0.25, 0.12) }
        }
    }

    component Rule: Rectangle {
        property bool heavy: false

        x: look.w * 0.05
        width: look.w * 0.9
        height: heavy ? Math.max(2, Math.round(look.w * 0.006)) : 1
        color: look.ink
    }

    Rule { y: look.w * 0.045; heavy: true }
    Rule { y: look.w * 0.058 }

    Text {
        width: look.w
        y: look.w * 0.065
        height: look.w * 0.11
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: "The Evening Chorus"
        color: look.ink
        font.family: look.masthead
        font.bold: look.masthead === "Georgia"
        font.pixelSize: Math.round(look.w * (look.masthead === "Georgia" ? 0.08 : 0.095))
    }

    Rule { y: look.w * 0.18 }

    Item {
        x: look.w * 0.05
        width: look.w * 0.9
        y: look.w * 0.186
        height: look.w * 0.04

        component Dateline: Text {
            anchors.verticalCenter: parent.verticalCenter
            color: look.ink
            font.family: "Georgia"
            font.pixelSize: Math.round(look.w * 0.024)
            font.letterSpacing: look.w * 0.002
        }

        Dateline { text: "VOL. XII  ·  NO. " + look.issue }
        Dateline { anchors.horizontalCenter: parent.horizontalCenter; text: Qt.formatDate(look.now, "d MMMM yyyy").toUpperCase() }
        Dateline { anchors.right: parent.right; text: "ONE SONG" }
    }

    Rule { y: look.w * 0.232; heavy: true }

    // The headline and the byline.
    Text {
        x: look.w * 0.05
        width: look.w * 0.9
        y: look.w * 0.255
        height: look.w * 0.19
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        text: look.title
        wrapMode: Text.Wrap
        maximumLineCount: 2
        elide: Text.ElideRight
        lineHeight: 0.95
        color: look.ink
        font.family: "Georgia"
        font.bold: true
        font.pixelSize: Math.round(look.w * 0.08)
    }

    Text {
        width: look.w
        y: look.w * 0.455
        horizontalAlignment: Text.AlignHCenter
        text: look.artist === "" ? "" : "By " + look.artist
        color: "#3a352c"
        font.family: "Georgia"
        font.italic: true
        font.pixelSize: Math.round(look.w * 0.032)
    }

    Rule { y: look.w * 0.505 }

    // The photograph, printed in dots.
    CardCover {
        id: photo

        x: look.w * 0.05
        y: look.w * 0.53
        width: look.w * 0.42
        height: width
        visible: false

        art: look.card !== null ? look.card.artwork : ""
        colour: look.card !== null ? look.card.base : "#777"
    }

    ShaderEffect {
        anchors.fill: photo

        property var source: ShaderEffectSource {
            sourceItem: photo
            hideSource: false
            live: true
            smooth: true
        }
        readonly property size size: Qt.size(width, height)
        // Fine enough for the picture to be made out at a card's size.
        property real pitch: Math.max(2.6, look.w * 0.0085)
        property color ink: look.ink
        property color paper: look.paper

        fragmentShader: "qrc:/lw/view/halftone.frag.qsb"
    }

    Text {
        x: photo.x
        width: photo.width
        y: photo.y + photo.height + look.w * 0.012
        text: "The record's sleeve, as it plays tonight."
        elide: Text.ElideRight
        color: "#4a4438"
        font.family: "Georgia"
        font.italic: true
        font.pixelSize: Math.round(look.w * 0.024)
    }

    // The column beside it.
    Rectangle {
        x: look.w * 0.505
        y: look.w * 0.53
        width: 1
        height: look.w * 0.45
        color: look.ink
        opacity: 0.6
    }

    Column {
        x: look.w * 0.54
        y: look.w * 0.53
        width: look.w * 0.41
        spacing: look.w * 0.014

        Text {
            text: "NOW PLAYING"
            color: "#9b2b1f"
            font.family: "Georgia"
            font.bold: true
            font.pixelSize: Math.round(look.w * 0.027)
            font.letterSpacing: look.w * 0.004
        }

        Text {
            width: parent.width
            text: look.title
            wrapMode: Text.Wrap
            maximumLineCount: 3
            elide: Text.ElideRight
            color: look.ink
            font.family: "Georgia"
            font.italic: true
            font.pixelSize: Math.round(look.w * 0.044)
        }

        Text {
            width: parent.width
            text: look.artist
            elide: Text.ElideRight
            color: "#3a352c"
            font.family: "Georgia"
            font.pixelSize: Math.round(look.w * 0.03)
        }

        Rectangle {
            width: parent.width * 0.3
            height: 1
            color: look.ink
        }

        Text {
            width: parent.width
            text: look.card !== null && look.card.lineCount > 0
                  ? "Line " + look.card.lineNumber + " of " + look.card.lineCount + ", "
                    + Qt.formatTime(look.now, "HH:mm") + "."
                  : Qt.formatTime(look.now, "HH:mm") + "."
            wrapMode: Text.Wrap
            color: "#3a352c"
            font.family: "Georgia"
            font.pixelSize: Math.round(look.w * 0.028)
        }
    }

    // The pull quote across the foot.
    Rule { y: look.w * 0.985; heavy: true }

    Text {
        x: look.w * 0.025
        y: look.w * 0.97
        text: "“"
        color: look.ink
        opacity: 0.3
        font.family: "Georgia"
        font.bold: true
        font.pixelSize: Math.round(look.w * 0.14)
    }

    Rule { y: look.w * 1.33 }

    Text {
        x: look.w * 0.05
        y: look.h - look.w * 0.065
        text: "LATE EDITION"
        color: look.ink
        font.family: "Georgia"
        font.pixelSize: Math.round(look.w * 0.022)
        font.letterSpacing: look.w * 0.004
    }

    Text {
        anchors.right: parent.right
        anchors.rightMargin: look.w * 0.05
        y: look.h - look.w * 0.065
        text: "Continued on page " + (look.issue % 20 + 2)
        color: look.ink
        font.family: "Georgia"
        font.italic: true
        font.pixelSize: Math.round(look.w * 0.022)
    }
}
