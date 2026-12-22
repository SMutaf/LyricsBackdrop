import QtQuick

import "card_specs.js" as Specs

// Player: the cover as large as the card is wide, melting towards its foot
// into a dark tone of its own, with the line being sung over it and the next
// one under. Below them the song as it has been heard so far: a bar for each
// stretch of it, as tall as it was loud, and a dot for each still to come.
//
// Drawn on a card of 520 by 760 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real u: look.width / 520
    readonly property bool playing: look.card !== null && look.card.spinning
    readonly property real progress: look.card !== null ? Math.max(0, Math.min(1, look.card.progress)) : 0

    readonly property color low: look.card !== null ? look.card.sparkLow : "#ff5c54"
    readonly property color high: look.card !== null ? look.card.sparkHigh : "#ffb866"

    // --- the cover, melting -----------------------------------------------------

    Item {
        id: picture

        width: look.width
        height: look.width
        visible: false

        CardCover {
            anchors.fill: parent
            art: look.card !== null ? look.card.artwork : ""
            colour: look.card !== null ? look.card.base : "#5b6b8c"
        }
    }

    ShaderEffect {
        anchors.fill: parent

        property var picture: ShaderEffectSource {
            sourceItem: picture
            hideSource: false
            live: true
            smooth: true
            mipmap: true
        }
        property size size: Qt.size(width, height)
        property color tone: look.card !== null
                             ? Qt.hsla(Math.max(0, look.card.base.hslHue),
                                       look.card.base.hslSaturation < 0.08 ? 0 : Math.min(0.55, Math.max(0.3, look.card.base.hslSaturation)),
                                       0.105, 1)
                             : "#17191d"

        fragmentShader: "qrc:/lw/view/card_melt.frag.qsb"
    }

    CardRim {
        anchors.fill: parent
        radius: look.card !== null ? look.card.corner : 0
        base: 0.07
        facing: 0.28
    }

    // --- the song as it was heard ------------------------------------------------

    CardLevel {
        id: level
        rhythm: look.card !== null ? look.card.rhythm : null
        on: look.playing
    }

    readonly property int stretches: 58
    readonly property real reached: look.progress * look.stretches
    readonly property int here: Math.min(look.stretches - 1, Math.floor(look.reached))

    // How loud each stretch was, as sums of what was heard in it and how many
    // times it was listened to. Nothing for one not heard: the song may have
    // been joined half way through, and its bar is then left short rather than
    // made up.
    property var sums: []
    property var counts: []
    // The quietest and the loudest stretch so far, which the bars run between:
    // a song has its own range, and not much of it at the loud end.
    property real quietest: 0
    property real widest: 1

    readonly property string playingNow: look.card !== null ? look.card.title + "\n" + look.card.artist : ""
    onPlayingNowChanged: {
        look.sums = [];
        look.counts = [];
    }

    // From nought to one, or below nought for a stretch not heard.
    function loudAt(index) {
        const count = look.counts[index] || 0;
        return count > 0 ? Math.max(0, Math.min(1, (look.sums[index] / count - look.quietest) / look.widest)) : -1;
    }

    Timer {
        interval: 150
        repeat: true
        running: level.hearing
        onTriggered: {
            const sums = look.sums.slice();
            const counts = look.counts.slice();
            sums[look.here] = (sums[look.here] || 0) + level.value;
            counts[look.here] = (counts[look.here] || 0) + 1;

            let low = 1;
            let high = 0;
            for (let i = 0; i < counts.length; ++i) {
                if (counts[i] > 0) {
                    low = Math.min(low, sums[i] / counts[i]);
                    high = Math.max(high, sums[i] / counts[i]);
                }
            }
            // Never so narrow a range that a steady song looks like a storm.
            const wide = Math.max(0.24, high - low);
            look.quietest = (low + high - wide) / 2;
            look.widest = wide;
            look.counts = counts;
            look.sums = sums;
        }
    }

    function between(from, to, share) {
        return Qt.rgba(from.r + (to.r - from.r) * share, from.g + (to.g - from.g) * share,
                       from.b + (to.b - from.b) * share, 1);
    }

    Repeater {
        model: look.stretches

        Rectangle {
            required property int index

            // How much of it has been played: the one being played grows out
            // of its dot and takes its colour as it goes.
            readonly property real gone: Math.max(0, Math.min(1, look.reached - index))
            readonly property real loud: gone > 0 ? look.loudAt(index) : -1

            width: Math.max(1.5, 3.8 * look.u)
            height: width + gone * Math.max(0, (loud < 0 ? 8 : 12 + 36 * loud) * look.u - width)
            radius: width / 2
            x: (40 + (index + 0.5) * 440 / look.stretches) * look.u - width / 2
            y: 668 * look.u - height / 2
            antialiasing: true
            color: look.between(Qt.color("#ffffff"),
                                look.between(look.low, look.high, Math.min(1, index / Math.max(1, look.reached))), gone)
            opacity: 0.34 + 0.66 * gone

            Behavior on height {
                NumberAnimation { duration: 160; easing.type: Easing.OutQuad }
            }
        }
    }

    // --- what it is, and how long it has been on -----------------------------------

    CardClock {
        id: ticker
        card: look.card
    }

    Text {
        id: time

        x: look.width - width - Math.round(40 * look.u)
        y: Math.round(702 * look.u)
        text: ticker.now
        color: "#ffffff"
        opacity: 0.8
        font.family: Specs.face
        font.pixelSize: Math.max(8, Math.round(17 * look.u))
        font.features: { "tnum": 1 }
    }
    Text {
        x: Math.round(40 * look.u)
        y: time.y
        width: time.x - x - Math.round(16 * look.u)
        text: look.card === null ? ""
              : look.card.artist === "" ? look.card.title
              : look.card.title === "" ? look.card.artist : look.card.title + ", " + look.card.artist
        color: "#ffffff"
        opacity: 0.8
        elide: Text.ElideRight
        font.family: Specs.face
        font.pixelSize: time.font.pixelSize
    }
}
