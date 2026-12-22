import QtQuick
import QtQuick.Shapes

// Sheet music: the cover of a song sold as sheet music a hundred years ago,
// when a hit was something you bought to play at home. Aged paper, a double
// rule in brown ink that turns into a leaf at every corner, the singer in
// italics over the song's name, the cover cut into a round plate as an
// engraver would, a phrase of the tune on its staff, and the line being sung
// under it.
CardPlate {
    id: look

    look: "sheet"

    readonly property color brown: "#7a2a1e"
    readonly property color ink: "#2b2013"

    CardPaper {
        anchors.fill: parent
        unit: look.u
        seed: 55
        base: "#f0e1c0"
        edgeColour: "#8c5622"
        clouds: 9
        grain: 5
        fibres: 34
        edge: 0.28
    }

    CardInk {
        anchors.fill: parent
        unit: look.u
        fine: look.fine

        // The border, drawn in the card's units and scaled to its size.
        Shape {
            id: border

            readonly property string corner: "M0 44C0 20 20 0 44 0M8 50C8 26 26 8 50 8M0 44C10 40 12 30 8 22C22 26 30 20 30 8"
            readonly property string leaf: "M11 11C20 13 27 20 29 29C20 27 13 20 11 11Z"
                                           + "M33.4 36a2.6 2.6 0 1 0 5.2 0a2.6 2.6 0 1 0 -5.2 0Z"
            readonly property var corners: [[26, 26, 1, 1], [634, 26, -1, 1], [26, 894, 1, -1], [634, 894, -1, -1]]

            // A path moved to a corner and turned over to face into it.
            function put(path) {
                return border.corners.map(c => {
                    let axis = 0;
                    let arc = false;
                    let count = 0;
                    return path.replace(/([a-zA-Z])|(-?\d+(?:\.\d+)?)/g, (all, letter, number) => {
                        if (letter !== undefined) {
                            axis = 0;
                            arc = letter === "a";
                            count = 0;
                            return letter;
                        }
                        const n = Number(number);
                        if (arc) {
                            // rx ry turn large sweep dx dy
                            const k = count++ % 7;
                            const v = k === 0 || k === 1 ? n * look.u : k === 4 ? (c[2] * c[3] < 0 ? 1 - n : n)
                                      : k === 5 ? n * c[2] * look.u : k === 6 ? n * c[3] * look.u : n;
                            return v.toFixed(2) + " ";
                        }
                        const v = axis++ % 2 === 0 ? c[0] + n * c[2] : c[1] + n * c[3];
                        return (v * look.u).toFixed(2) + " ";
                    });
                }).join("");
            }
            function scaled(path) {
                return path.replace(/\d+(\.\d+)?/g, n => (Number(n) * look.u).toFixed(2) + " ");
            }

            anchors.fill: parent
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeWidth: Math.max(1, 3 * look.u)
                strokeColor: look.brown
                fillColor: "transparent"
                PathSvg { path: border.scaled("M70 26L590 26M70 894L590 894M26 70L26 850M634 70L634 850") }
            }
            ShapePath {
                strokeWidth: Math.max(0.8, 1.1 * look.u)
                strokeColor: look.brown
                fillColor: "transparent"
                PathSvg { path: border.scaled("M76 34L584 34M76 886L584 886M34 76L34 844M626 76L626 844") }
            }
            ShapePath {
                strokeWidth: Math.max(0.8, 1.3 * look.u)
                strokeColor: look.brown
                fillColor: "transparent"
                PathSvg { path: border.put(border.corner) }
            }
            ShapePath {
                strokeWidth: -1
                fillColor: look.brown
                PathSvg { path: border.put(border.leaf) }
            }
        }

        CardType {
            u: look.u
            x: look.at(84)
            width: look.at(492)
            down: 62
            tall: 38
            size: 27
            horizontalAlignment: Text.AlignHCenter
            text: look.artist
            color: look.brown
            font.family: "Playfair Display"
            font.italic: true
        }
        CardType {
            u: look.u
            x: look.at(70)
            width: look.at(520)
            down: 100
            tall: 72
            size: 58
            spaced: -0.012
            smallest: 0.45
            horizontalAlignment: Text.AlignHCenter
            text: look.title
            color: look.ink
            font.family: "Playfair Display"
            font.weight: Font.ExtraBold
        }

        // The plate, in a ring with a bead chain round it.
        CardPrint {
            x: look.at(205)
            y: look.at(206)
            width: look.at(250)
            height: width
            round: width / 2
            art: look.art
            colour: look.base
            unit: look.u
            fine: look.fine
            way: "lines"
            pitch: 3.1
            hard: 1.15
            middle: 0.5
            ink: "#6b2117"
        }
        Rectangle {
            x: look.at(330) - width / 2
            y: look.at(331) - width / 2
            width: look.at(256)
            height: width
            radius: width / 2
            color: "transparent"
            border.width: look.px(3)
            border.color: look.brown
        }
        Repeater {
            model: 72
            Rectangle {
                required property int index

                readonly property real angle: index / 72 * Math.PI * 2

                width: Math.max(1.6, 3 * look.u)
                height: width
                radius: width / 2
                x: (330 + Math.cos(angle) * 133) * look.u - width / 2
                y: (331 + Math.sin(angle) * 133) * look.u - width / 2
                color: look.brown
                antialiasing: true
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

            x: look.at(64)
            y: look.at(498)
            width: look.at(532)
            height: look.at(130)

            // How many places on the staff, and the gap between two.
            readonly property int places: 8
            readonly property real gap: (tune.width - tune.from) / tune.places
            // Where they start, past the clef; where the staff's top line is; and
            // half a space of it, for notes sit on its lines and between them.
            readonly property real from: look.at(58)
            readonly property real staff: look.at(26)
            readonly property real space: 11 * look.u
            readonly property real half: tune.space / 2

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

            // The staff, its clef, and the bar that ends it.
            Repeater {
                model: 5
                Rectangle {
                    required property int index
                    y: Math.round(tune.staff + index * tune.space)
                    width: tune.width
                    height: look.px(1.2)
                    color: look.ink
                }
            }
            Text {
                x: look.at(4)
                y: Math.round(tune.staff + tune.space * 3.62 - baselineOffset)
                text: "\uD834\uDD1E"
                color: look.ink
                font.family: "Segoe UI Symbol"
                font.pixelSize: look.pt(62)
            }
            Rectangle {
                x: tune.width - width
                y: tune.staff
                width: look.px(4)
                height: Math.round(tune.space * 4)
                color: look.ink
            }

            // Whether the note in a place and the next are joined by a beam:
            // the third and fourth of every four, when both are filled.
            function joined(at) {
                if (at < 0 || at + 1 >= notes.count || (tune.count + at) % 4 !== 2) {
                    return false;
                }
                return notes.get(at).kind === "filled" && notes.get(at + 1).kind === "filled";
            }

            // The notes, each in its place.
            Repeater {
                model: notes

                Item {
                    id: place

                    required property int index
                    required property int step
                    required property string kind

                    // Joined to the one after it, or before, or neither.
                    readonly property bool leads: { void tune.count; return tune.joined(place.index); }
                    readonly property bool ends: { void tune.count; return tune.joined(place.index - 1); }
                    readonly property int other: place.leads ? notes.get(place.index + 1).step
                                                 : place.ends ? notes.get(place.index - 1).step : place.step
                    // Low on the staff the stem goes up; high, it goes down.
                    // Two that are joined go the same way.
                    readonly property bool stemUp: place.step + place.other >= 8

                    x: Math.round(tune.from + tune.gap * (place.index + 0.5)
                                  + (place.leads ? tune.gap * 0.1 : place.ends ? -tune.gap * 0.1 : 0))
                    y: Math.round(tune.staff + place.step * tune.half)

                    // The head: filled, or open with a ring of ink.
                    Rectangle {
                        opacity: place.kind !== "rest" ? 1 : 0
                        x: -width / 2
                        y: -height / 2
                        width: 14.4 * look.u
                        height: 10 * look.u
                        radius: height / 2
                        rotation: -20
                        antialiasing: true
                        color: place.kind === "filled" ? look.ink : "transparent"
                        border.width: place.kind === "filled" ? 0 : Math.max(1, 2.1 * look.u)
                        border.color: look.ink
                    }
                    Rectangle {
                        opacity: place.kind !== "rest" ? 1 : 0
                        x: place.stemUp ? 5.6 * look.u : -6.8 * look.u
                        y: place.stemUp ? -height : 0
                        width: look.px(1.4)
                        height: 34 * look.u
                        color: look.ink
                    }
                    // The beam, from this stem's end to the next one's.
                    Shape {
                        opacity: place.leads ? 1 : 0
                        preferredRendererType: Shape.CurveRenderer

                        ShapePath {
                            strokeWidth: -1
                            fillColor: look.ink

                            PathSvg {
                                path: {
                                    const x0 = (place.stemUp ? 5.6 : -6.8) * look.u;
                                    const x1 = x0 + tune.gap * 0.8 + look.px(1.4);
                                    const y0 = (place.stemUp ? -34 : 34) * look.u;
                                    const y1 = y0 + (place.other - place.step) * tune.half;
                                    const deep = (place.stemUp ? 5 : -5) * look.u;
                                    return "M" + x0 + " " + y0 + "L" + x1 + " " + y1 + "L" + x1 + " " + (y1 + deep)
                                           + "L" + x0 + " " + (y0 + deep) + "Z";
                                }
                            }
                        }
                    }

                    // A rest: a short thick bar hanging in the middle of the staff.
                    Rectangle {
                        opacity: place.kind === "rest" ? 1 : 0
                        x: -8 * look.u
                        y: tune.staff + tune.space - place.y
                        width: 16 * look.u
                        height: tune.half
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
                x: Math.round(tune.from + tune.gap * (after + 1))
                y: tune.staff
                width: look.px(1.4)
                height: Math.round(tune.space * 4)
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
}
