import QtQuick
import lw.view

import "screens.js" as Screens
import "statue.js" as Round
import "../lyricstyles/singing.js" as Singing

// A statue of leaves in the middle of an empty room. The words come out from behind her,
// go round to the front in an oval, one by one where it is known when each is sung, are read
// there, and go on round the other side and behind her again. Every line that comes turns her a little and stirs her cloth.
Item {
    id: root

    required property var s

    readonly property real lead: Round.lead

    readonly property var made: root.s.options

    readonly property var stand: Round.standOn(root.width, root.height)
    readonly property var oval: Round.ovalOn(Math.max(1, root.width), Math.max(1, root.height), figure.eye)

    SongClock {
        id: songTime
        s: root.s
        onStepped: root.stir()
    }

    // --- how she turns ------------------------------------------------------------------------

    // When the last lines came, by her own clock, and how many have come and turned her for
    // good. A song that is moved is one line that comes, however far it was moved.
    property var pushes: []
    property int before: 0
    readonly property var pushed: Round.pushedBy(root.pushes, songTime.now)
    readonly property real turned: root.s.posed ? Round.turnOf(root.made.look, root.made.look === "turn" ? 6.4 : 0, 0)
        : Round.turnOf(root.made.look, root.before + root.pushed.turned, songTime.now)

    Connections {
        target: root.s
        function onKChanged() {
            const last = root.pushes.length > 0 ? root.pushes[root.pushes.length - 1] : -9;
            if (root.s.k >= 0 && songTime.now - last > 0.3) { root.pushes = root.pushes.concat([songTime.now]); }
        }
    }

    function stir() {
        const over = root.pushes.filter(at => songTime.now - at >= Round.push).length;
        if (over > 0) {
            // Together, so that she does not jump between the two.
            const left = root.pushes.slice(over);
            root.pushes = [];
            root.before += over;
            root.pushes = left;
        }
    }

    // --- the room -------------------------------------------------------------------------------

    function asIs(colour) {
        const c = Qt.color(colour);
        return Qt.vector3d(c.r, c.g, c.b);
    }

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property vector2d room: Qt.vector2d(root.width / root.stand.unit, root.height / root.stand.unit)
        property vector2d foot: Qt.vector2d(root.stand.x / root.stand.unit, root.stand.y / root.stand.unit + 0.4875)
        property vector3d ground: root.asIs(root.made.background)

        fragmentShader: "qrc:/lw/view/screen_statue_room.frag.qsb"
    }

    // What is in the room, by how near it is: she stands in the middle of it at nothing.
    Item {
        id: room
        anchors.fill: parent
    }

    // --- the statue ------------------------------------------------------------------------------

    // Only as much of the display as she takes, however she is turned.
    LeafStatue {
        id: figure

        objectName: "statue"

        x: root.stand.x - width / 2
        width: root.stand.unit * 0.68
        height: root.height

        fixedColorBufferWidth: Math.max(1, Math.ceil(figure.width * root.s.pixel))
        fixedColorBufferHeight: Math.max(1, Math.ceil(figure.height * root.s.pixel))

        unit: root.stand.unit
        middle: Qt.point(figure.width / 2, root.stand.y)
        turned: root.turned
        time: root.s.posed ? 0 : songTime.now
        wind: root.s.posed ? 0 : root.pushed.wind
    }

    ShaderEffectSource {
        id: workedOut

        sourceItem: figure
        hideSource: true
        visible: false
        smooth: true
        width: figure.width
        height: figure.height
        textureSize: Qt.size(figure.fixedColorBufferWidth, figure.fixedColorBufferHeight)
    }

    // Her own colour is the dark of her. A light one has its shadows darker than itself, and
    // a dark one goes up to white where the light falls.
    readonly property real light: Screens.brightness(Qt.color(root.made.statue))

    ShaderEffect {
        parent: room
        z: 0
        x: figure.x
        width: figure.width
        height: figure.height

        property var her: workedOut
        property vector3d low: root.asIs(Screens.between("#000000", root.made.statue, 1 - 0.62 * Math.sqrt(root.light)))
        property vector3d high: root.asIs(Screens.between(root.made.statue, "#ffffff", 1 - 0.1 * root.light))
        property vector3d ground: root.asIs(root.made.background)

        fragmentShader: "qrc:/lw/view/screen_statue.frag.qsb"
    }

    // --- the words ---------------------------------------------------------------------------------

    // Light words throw a shadow on her, by which they stand off her.
    readonly property real shade: Screens.brightness(Qt.color(root.made.over)) > 0.4 ? 0.72 : 0

    // Once a line has settled the next one is made, while nothing moves much.
    readonly property bool settled: root.s.age > Math.min(2.0, Math.max(0.4, root.s.now.end - root.s.now.t - 0.6))

    FontMetrics {
        id: rule
        font.family: "Abril Fatface"
        font.pixelSize: 200
    }

    // The line before, the one that is on and the one after it, which take turns.
    Repeater {
        model: 3

        delegate: Item {
            id: turn

            required property int index
            objectName: "statueTurn"

            readonly property int n: {
                for (let d = -1; d < 2; ++d) {
                    if ((root.s.k + d + 3) % 3 === turn.index) {
                        return d === 1 && !root.settled ? root.s.k - 2 : root.s.k + d;
                    }
                }
                return -1;
            }
            readonly property bool there: turn.n >= 0 && turn.n < root.s.turns.length
            readonly property var it: turn.there ? root.s.turns[turn.n] : Screens.nothing
            readonly property string text: !turn.there ? "" : turn.it.rest ? root.s.restText : turn.it.text

            // Not on yet, only being made ready.
            readonly property bool coming: turn.n > root.s.k

            readonly property var said: Screens.wordsOf(turn.it, turn.text)
            readonly property bool timed: turn.said.timed
            readonly property var words: turn.said.list
            readonly property var block: turn.text === "" || rule.font.pixelSize !== 200 || root.width < 200
                ? ({ size: 1, lead: 1, rows: [], w: 0, h: 0 })
                : Screens.blockOf(rule, turn.words, { size: root.stand.unit * 0.150, width: root.oval.front * root.stand.unit,
                                                      high: root.stand.unit * (root.stand.tall ? 0.34 : 0.25),
                                                      most: root.stand.tall ? 4 : 3, lead: 0.98 })
            readonly property var written: turn.block.rows.length === 0 ? [] : Screens.placesOf(rule, turn.block.pieces, turn.block)
            readonly property int many: turn.words.length
            readonly property int way: Singing.way(turn.text) < 0 ? -1 : 1

            // How far it is from the front to where none of the line is seen.
            readonly property real reach: root.oval.half + (turn.block.w / 2 + turn.block.size * 0.2) / root.stand.unit

            readonly property real lasts: Math.min(60, turn.it.end - turn.it.t)
            readonly property var after: turn.n >= -1 && turn.n + 1 < root.s.turns.length ? root.s.turns[turn.n + 1] : Screens.nothing
            readonly property real next: Math.min(60, turn.after.end - turn.after.t)

            // How long it has been on its way in and on its way out.
            readonly property real at: root.s.t + root.s.lead + (root.s.posed ? 0 : root.s.held)
            readonly property real age: turn.n === root.s.k ? root.s.age : turn.at - turn.it.t
            readonly property real off: turn.n < root.s.k ? turn.at - turn.it.end : 0
            readonly property real through: root.s.posed || turn.lasts >= 60 ? 0.5 : Screens.clamp((turn.age - root.s.lead) / turn.lasts, -0.5)

            readonly property bool seen: turn.text !== "" && turn.n > root.s.k - 2 && turn.off < 1.12 * Round.sweepOf(turn.next) + 0.02
            // Too faint to be seen and just enough for its letters to be made.
            readonly property real much: turn.coming ? 0.0015 : 1

            Repeater {
                model: turn.written.length

                // What a word draws is in the room and not in the word: it goes with it at once.
                onItemRemoved: (index, item) => { item.dropped = true; }

                delegate: Item {
                    id: word

                    required property int index
                    readonly property var place: turn.written[word.index] || ({ x: 0, y: 0, w: 1, row: 0, text: "" })

                    readonly property real size: turn.block.size
                    readonly property real late: Round.lateOf(word.index, word.place.row - (turn.block.rows.length - 1) / 2, turn.written.length,
                                                              turn.n < root.s.k ? turn.next : turn.lasts)
                    readonly property real come: root.s.posed || turn.coming ? 1
                        : !turn.timed ? (turn.age - word.late) / Round.sweepOf(turn.lasts)
                        : turn.n < root.s.k ? 1
                        : root.s.sung(Round.setsOut(word.place.s, turn.words[turn.many - 1].s, turn.lasts), word.index) / Round.rideOf(turn.lasts)
                    readonly property real go: root.s.posed || turn.coming ? 0 : Screens.clamp((turn.off - word.late) / Round.sweepOf(turn.next))

                    // Where it is along the oval, and how far round that is.
                    readonly property real s: (word.place.x + word.place.w / 2) / root.stand.unit
                        + Round.offOf(turn.way, turn.reach, word.come, word.go, turn.coming ? 0.5 : turn.through, turn.lasts)
                    readonly property real angle: Round.angleAt(root.oval, word.s)
                    readonly property real near: root.oval.rz * Math.cos(word.angle)
                    readonly property bool front: word.near >= 0

                    // It turns over where the oval is seen to turn back, so that it is never
                    // read from behind, and is flat as it does.
                    readonly property real over: Math.abs(word.s) - root.oval.edge
                    readonly property vector4d bent: Qt.vector4d(word.angle, word.over < 0 ? 1 : -1,
                                                                 Screens.smooth(0.02, 0.30, Math.abs(word.over)), sheet.width / root.stand.unit)

                    // Behind her there is a place it comes out of, and one it goes into.
                    readonly property int side: word.go > 0 ? -turn.way : turn.way
                    readonly property vector2d shown: Qt.vector2d(root.oval.half - word.side * word.s, -word.side * word.bent.y)

                    // How high it hangs, and how much of its sheet is above and below its line.
                    readonly property real bob: root.s.posed || turn.coming ? 0 : 0.0050 * Math.sin(songTime.now * 0.95 + word.index * 1.3)
                    readonly property vector3d hung: Qt.vector3d(root.oval.y - word.place.y / root.stand.unit + word.bob,
                                                                 1.02 * word.size / root.stand.unit, 0.40 * word.size / root.stand.unit)

                    property bool dropped: false
                    readonly property bool seen: !word.dropped && turn.seen && word.go < 1 && word.come > 0

                    // Written once, and then bent and moved about as a picture.
                    Item {
                        id: sheet

                        readonly property real pad: word.size * 0.16
                        readonly property real k: word.size / 200

                        width: word.place.w + 2 * sheet.pad
                        height: word.size * 1.42

                        Text {
                            x: sheet.pad
                            y: word.size * 1.02 - baselineOffset * sheet.k
                            text: word.place.text
                            color: "#ffffff"
                            font: rule.font
                            renderType: Text.CurveRendering
                            transform: Scale { xScale: sheet.k; yScale: sheet.k }
                        }
                    }

                    ShaderEffectSource {
                        id: written

                        sourceItem: sheet
                        hideSource: true
                        visible: false
                        smooth: true
                        mipmap: true
                        width: sheet.width
                        height: sheet.height
                        // What is in front is nearer, and larger for it.
                        textureSize: Qt.size(Math.max(1, Math.ceil(sheet.width * root.s.pixel * 1.45)),
                                             Math.max(1, Math.ceil(sheet.height * root.s.pixel * 1.45)))
                    }

                    component Bent: ShaderEffect {
                        parent: room
                        width: root.width
                        height: root.height
                        visible: word.seen
                        opacity: turn.much

                        property var source: written
                        property var her: workedOut
                        property vector4d eye: figure.eye
                        property vector4d stand: Qt.vector4d(root.stand.x, root.stand.y, root.stand.unit, root.oval.rx)
                        property vector4d bent: word.bent
                        property vector4d hung: Qt.vector4d(word.hung.x, word.hung.y, word.hung.z, root.oval.rz)
                        property vector2d shown: word.shown
                        // Where on the display her picture is.
                        property vector2d hers: Qt.vector2d(figure.x, figure.width)
                        property real high: figure.height
                        property real shade: root.shade
                        property real front: word.front ? 1 : 0
                        property vector3d ink: root.asIs(root.made.lyrics)
                        property vector3d over: root.asIs(root.made.over)
                        property vector3d ground: root.asIs(root.made.background)

                        mesh: GridMesh { resolution: Qt.size(16, 1) }
                        vertexShader: "qrc:/lw/view/screen_round.vert.qsb"
                    }

                    Bent {
                        z: 0.0001
                        visible: word.seen && word.front && root.shade > 0
                                 && Math.abs(root.stand.unit * root.oval.rx * Math.sin(word.angle)) < figure.width / 2 + sheet.width * 0.75
                        fragmentShader: "qrc:/lw/view/screen_round_shade.frag.qsb"
                    }

                    Bent {
                        objectName: "statueWord"
                        z: word.near + (word.front ? 0.001 : -0.001)
                        fragmentShader: "qrc:/lw/view/screen_round.frag.qsb"
                    }
                }
            }
        }
    }
}
