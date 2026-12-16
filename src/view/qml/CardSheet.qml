import QtQuick
import QtQuick.Effects
import QtQuick.Shapes

// Sheet music: the cover of a song sold as sheet music a hundred years ago,
// when a hit was something you bought to play at home. Aged paper, a
// double border in brown ink, the band presenting the song in italics, the
// song's name large, the cover in a round sepia vignette, a bar of the tune
// on its staff, and the line being sung under it.
//
// Drawn on a sheet of 580 by 820 units; everything below is in those.
Item {
    id: look

    property Item card
    readonly property real w: look.width
    readonly property real h: look.height
    readonly property real u: look.w / 580

    readonly property color base: look.card !== null ? look.card.base : "#7a2c1d"
    readonly property color brown: "#7a2c1d"
    readonly property color ink: "#2d2418"

    function px(n) {
        return Math.max(1, Math.round(n * look.u));
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#f1e5c8" }
            GradientStop { position: 1.0; color: "#e6d4ad" }
        }
    }

    // Foxing: the brown spots old paper gets.
    Repeater {
        model: 18
        Rectangle {
            required property int index
            readonly property real r: Math.sin(index * 91.7) * 43758.5
            x: (r - Math.floor(r)) * look.w
            y: ((r * 7) - Math.floor(r * 7)) * look.h
            width: look.px(6 + ((r * 3) - Math.floor(r * 3)) * 18)
            height: width
            radius: width / 2
            color: Qt.rgba(0.55, 0.38, 0.18, 0.08)
        }
    }

    // The double border.
    Rectangle {
        x: look.px(22); y: look.px(22)
        width: look.w - look.px(44); height: look.h - look.px(44)
        color: "transparent"
        border.width: look.px(3)
        border.color: look.brown
    }
    Rectangle {
        x: look.px(32); y: look.px(32)
        width: look.w - look.px(64); height: look.h - look.px(64)
        color: "transparent"
        border.width: look.px(1.5)
        border.color: look.brown
    }

    Text {
        y: look.px(52)
        width: look.w
        horizontalAlignment: Text.AlignHCenter
        text: (look.card !== null && look.card.artist !== "" ? look.card.artist : "The Band") + " present"
        color: look.brown
        elide: Text.ElideRight
        leftPadding: look.px(50)
        rightPadding: look.px(50)
        font.family: "Playfair Display"
        font.italic: true
        font.pixelSize: Math.round(look.px(26))
    }

    Text {
        x: look.px(50)
        y: look.px(92)
        width: look.w - look.px(100)
        height: look.px(140)
        text: look.card !== null ? look.card.title : ""
        color: look.ink
        wrapMode: Text.Wrap
        maximumLineCount: 2
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        fontSizeMode: Text.Fit
        minimumPixelSize: Math.round(look.px(24))
        lineHeight: 0.95
        font.family: "Playfair Display"
        font.weight: Font.Bold
        font.pixelSize: Math.round(look.px(64))
    }

    // The vignette.
    Rectangle {
        x: (look.w - width) / 2
        y: look.px(244)
        width: look.px(270)
        height: width
        radius: width / 2
        color: look.brown

        CardCover {
            id: photo
            anchors.fill: parent
            anchors.margins: look.px(7)
            radius: width / 2
            art: look.card !== null ? look.card.artwork : ""
            colour: look.base
            visible: false
        }
        MultiEffect {
            anchors.fill: photo
            source: photo
            colorization: 0.65
            colorizationColor: "#8a5a2b"
            contrast: 0.1
        }
    }

    // A bar of the tune. While the song plays the notes step along it from
    // right to left, one place on each beat -- a jump, as a page of music is
    // read, not a glide. Each new note is the song's own: set as high on
    // the staff as the loudest pitch in the middle of the sound at that
    // beat, a filled note on a hit and an open one when it is quiet, a rest
    // when there is next to nothing. Without the sound to read, a tune of
    // its own steps along instead, one that wanders too freely to be learnt.
    Item {
        id: tune

        x: look.px(60)
        y: look.px(552)
        width: look.w - look.px(120)
        height: look.px(64)

        // How many places on the staff, and the gap between two.
        readonly property int places: 8
        readonly property real gap: tune.width / tune.places
        // Half a staff space, in units: notes sit on lines and in spaces.
        readonly property real half: look.px(6)

        // What is in each place, left to right: how far down the staff from
        // the top line in half spaces (0 to 9), and what kind -- "filled",
        // "open" or "rest". A list the first of which is dropped and a new
        // one put on the end at each step; the bar lines, every four notes,
        // step along with them.
        ListModel {
            id: notes

            ListElement { step: 6; kind: "filled" }
            ListElement { step: 4; kind: "filled" }
            ListElement { step: 5; kind: "filled" }
            ListElement { step: 8; kind: "open" }
            ListElement { step: 7; kind: "filled" }
            ListElement { step: 3; kind: "filled" }
            ListElement { step: 4; kind: "rest" }
            ListElement { step: 6; kind: "filled" }
        }
        property int count: 0
        // The song's lately darkest and brightest, and its usual loudness.
        property real lowest: 0.5
        property real highest: 0.5
        property real usual: 0.3

        readonly property var rhythm: look.card !== null ? look.card.rhythm : null
        readonly property bool moving: look.card !== null && look.card.notesMove && look.card.spinning
        readonly property bool hearing: tune.moving && tune.rhythm !== null && tune.rhythm.active

        // The tune of its own: a walk, mostly by steps, now and then a leap,
        // from a seed that changes with the song.
        property int seed: 12345
        function wander() {
            tune.seed = (tune.seed * 1103515245 + 12345) % 2147483648;
            return tune.seed / 2147483648;
        }

        function step() {
            const last = notes.get(notes.count - 1);
            let note = { step: last.step, kind: "filled" };

            if (tune.hearing && tune.rhythm.bins !== undefined && tune.rhythm.bins.length > 8) {
                const bins = tune.rhythm.bins;
                const low = Math.floor(bins.length * 0.2);
                const high = Math.floor(bins.length * 0.85);
                // Where the sound's weight sits between low and high -- its
                // centre of brightness -- and how loud it is.
                let weight = 0;
                let total = 0;
                for (let b = low; b < high; ++b) {
                    const v = bins[b] * bins[b];
                    weight += v * (b - low);
                    total += v;
                }
                const centre = total > 0 ? weight / total / (high - low - 1) : 0.5;
                const level = Math.sqrt(total / (high - low));

                // Set against what this song has done lately, so its notes
                // use the whole staff whatever its sound: the brightest of
                // late at the top, the darkest at the bottom.
                tune.lowest = Math.min(centre, tune.lowest + 0.02);
                tune.highest = Math.max(centre, tune.highest - 0.02);
                tune.usual = tune.usual + (level - tune.usual) * 0.15;
                const span = Math.max(0.05, tune.highest - tune.lowest);
                note.step = Math.max(0, Math.min(9, Math.round(9 - 9 * (centre - tune.lowest) / span)));
                note.kind = level < tune.usual * 0.55 ? "rest"
                          : (tune.rhythm.kick > 0.5 || level > tune.usual * 1.05) ? "filled" : "open";
            } else {
                const roll = tune.wander();
                const by = roll < 0.35 ? -1 : roll < 0.7 ? 1 : roll < 0.8 ? -2 : roll < 0.9 ? 2 : (roll < 0.95 ? 3 : -3);
                note.step = Math.max(0, Math.min(9, last.step + by));
                const kind = tune.wander();
                note.kind = kind < 0.72 ? "filled" : kind < 0.92 ? "open" : "rest";
            }

            tune.count += 1;
            notes.remove(0);
            notes.append(note);
        }

        // On the beat when the beat is known.
        property real lastPhase: 0
        Connections {
            target: tune.rhythm
            enabled: tune.hearing && tune.rhythm.tempoBpm > 0
            function onChanged() {
                const phase = tune.rhythm.tempoPhase;
                if (phase < tune.lastPhase - 0.5) {
                    tune.step();
                }
                tune.lastPhase = phase;
            }
        }
        // Otherwise at a walking pace of its own.
        Timer {
            interval: 520
            repeat: true
            running: tune.moving && !(tune.hearing && tune.rhythm.tempoBpm > 0)
            onTriggered: tune.step()
        }

        Connections {
            target: look.card
            function onTitleChanged() {
                let seed = 7;
                const title = look.card.title;
                for (let i = 0; i < title.length; ++i) {
                    seed = (seed * 31 + title.charCodeAt(i)) % 2147483648;
                }
                tune.seed = seed;
            }
        }

        // The staff.
        Repeater {
            model: 5
            Rectangle {
                required property int index
                y: look.px(8) + index * look.px(12)
                width: parent.width
                height: look.px(1.6)
                color: look.ink
            }
        }

        // The notes, each in its place.
        Repeater {
            model: notes

            Item {
                id: place

                required property int index
                required property int step
                required property string kind
                readonly property var note: ({ step: place.step, kind: place.kind })
                // Low on the staff the stem goes up; high, it goes down.
                readonly property bool stemUp: place.note.step >= 4

                x: Math.round(tune.gap * (place.index + 0.5))
                y: look.px(8) + Math.round(place.note.step * tune.half)

                // The head: filled, or open with a ring of ink.
                Rectangle {
                    opacity: place.note.kind !== "rest" ? 1 : 0
                    x: -look.px(8)
                    y: -look.px(5.5)
                    width: look.px(16)
                    height: look.px(11)
                    radius: height / 2
                    rotation: -20
                    color: place.note.kind === "filled" ? look.ink : "transparent"
                    border.width: place.note.kind === "filled" ? 0 : look.px(2.4)
                    border.color: look.ink
                }
                Rectangle {
                    opacity: place.note.kind !== "rest" ? 1 : 0
                    x: place.stemUp ? look.px(6) : -look.px(8)
                    y: place.stemUp ? -look.px(40) : 0
                    width: look.px(2)
                    height: look.px(40)
                    color: look.ink
                }

                // A rest: a short thick bar hanging in the middle of the staff.
                Rectangle {
                    opacity: place.note.kind === "rest" ? 1 : 0
                    x: -look.px(9)
                    y: look.px(28) - place.y
                    width: look.px(18)
                    height: look.px(7)
                    color: look.ink
                }
            }
        }

        // The bar lines, one after every fourth note, stepping along with
        // the notes.
        //
        // Here and in the notes, what comes and goes is faded, not hidden:
        // drawn into the card's picture, a part that is hidden and then
        // shown again can fail to be drawn again.
        component BarLine: Rectangle {
            // Which note it comes after.
            property int after: 0

            opacity: after >= 0 && after < tune.places - 1 ? 1 : 0
            x: Math.round(tune.gap * (after + 1))
            y: look.px(8)
            width: look.px(1.6)
            height: look.px(48) + look.px(1.6)
            color: look.ink
        }
        BarLine {
            after: 3 - (tune.count % 4)
        }
        BarLine {
            after: 7 - (tune.count % 4)
        }
    }
}
