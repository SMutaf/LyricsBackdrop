import QtQuick

// The tiles of a split-flap board, one letter on each. A tile on its way to a
// letter turns through the ones before it on its drum, flap by flap.
//
// Two pictures as small as the board has tiles say which letter each one had and
// has, one more holds every letter there is, and the rest is worked out by the
// graphics card, so a board of two hundred tiles is one thing to draw.
Item {
    id: root

    property int columns: 1
    property int rows: 1
    // In pixels of the screen, all of them whole, so that every tile has edges as
    // sharp as the next; and how many of them a unit is.
    property int across: 10
    property int tall: 18
    property int gap: 2
    property real pixel: 1

    property var drum: [" "]
    // What stands on the tiles by turns, and whether it is the odd one that is on.
    property var even: []
    property var odd: []
    property bool second: false
    // When each of them is sung, as shares of the line, where the words come one by one: see
    // sung.glsl. All the rest are cleared as the line comes, and turn when it is their time.
    property var evenMoments: []
    property var oddMoments: []
    property vector4d told: Qt.vector4d(9, 0, 9, 0)

    // How long it has been on, in seconds, and how the flaps fall: how many of
    // them at most, how long one takes and the last one, and how long the board
    // takes to set out from one end to the other.
    property real age: 9
    property int most: 7
    property real flap: 0.04
    property real last: 0.11
    property real sweep: 0.22

    property color ink: "#f3eee3"
    property color ground: "#0a0a0b"
    property string face: "Oswald"
    property int weight: 600
    // How high a capital stands on its tile.
    property real capital: 0.66

    width: (root.columns * (root.across + root.gap) - root.gap) / root.pixel
    height: (root.rows * (root.tall + root.gap) - root.gap) / root.pixel

    readonly property var places: {
        const found = {};
        for (let i = 0; i < root.drum.length; ++i) {
            found[root.drum[i]] = i;
        }
        return found;
    }

    component Written: Item {
        id: written

        property var cells: []
        property var moments: []
        readonly property alias picture: map

        Item {
            id: dots

            width: root.columns
            height: root.rows
            visible: false

            Repeater {
                model: root.columns * root.rows

                delegate: Rectangle {
                    required property int index
                    readonly property int place: root.places[written.cells[index]] || 0

                    x: index % root.columns
                    y: Math.floor(index / root.columns)
                    width: 1
                    height: 1
                    antialiasing: false
                    color: Qt.rgba((place % 256) / 255, Math.floor(place / 256) / 255, Math.min(1, written.moments[index] || 0), 1)
                }
            }
        }

        ShaderEffectSource {
            id: map

            sourceItem: dots
            visible: false
            smooth: false
            textureSize: Qt.size(root.columns, root.rows)
        }
    }

    Written { id: evenly; cells: root.even; moments: root.evenMoments }
    Written { id: oddly; cells: root.odd; moments: root.oddMoments }

    // --- the letters -----------------------------------------------------------

    FontMetrics {
        id: rule
        font.family: root.face
        font.weight: root.weight
        font.pixelSize: 200
    }

    // As near to square as so many tiles can be.
    readonly property int abreast: Math.max(1, Math.ceil(Math.sqrt(root.drum.length * root.tall / root.across)))
    readonly property int deep: Math.ceil(root.drum.length / root.abreast)

    Item {
        id: letters

        readonly property real w: root.across / root.pixel
        readonly property real h: root.tall / root.pixel
        readonly property real cap: rule.font.pixelSize === 200 ? -rule.tightBoundingRect("H").y / 200 : 0.8
        readonly property real size: root.capital * letters.h / Math.max(0.1, letters.cap)

        width: root.abreast * letters.w
        height: root.deep * letters.h
        visible: false

        Repeater {
            model: root.drum

            // Each in a room of its own: the marks of some scripts reach further
            // than they say they do, and would show on the next letter's tile.
            delegate: Item {
                id: letter

                required property int index
                required property string modelData

                // One too wide for its tile is pressed, and past what it bears made
                // smaller as well; one with something over or under it is made a
                // little lower and moved to stay on the tile.
                readonly property rect box: rule.font.pixelSize === 200 ? rule.tightBoundingRect(letter.modelData) : Qt.rect(0, 0, 1, 1)
                readonly property real over: -letter.box.y / 200 * letters.size
                readonly property real under: (letter.box.y + letter.box.height) / 200 * letters.size
                readonly property real room: letters.w * 0.86 / Math.max(1, sign.implicitWidth)
                readonly property real pressed: Math.min(1, letter.room * 1.5)
                readonly property real high: Math.min(letter.pressed, letters.h * 0.92 / Math.max(1, letter.over + letter.under))
                // Where on the tile it stands.
                readonly property real foot: Math.max(letters.h * 0.03 + letter.over * letter.high,
                                                      Math.min(letters.h * 0.975 - letter.under * letter.high,
                                                               letters.h * (1 + root.capital * letter.pressed) / 2))

                x: letter.index % root.abreast * letters.w
                y: Math.floor(letter.index / root.abreast) * letters.h
                width: letters.w
                height: letters.h
                clip: true

                Text {
                    id: sign

                    x: (letters.w - sign.implicitWidth) / 2
                    y: letter.foot - sign.baselineOffset
                    text: letter.modelData
                    color: "white"
                    font.family: root.face
                    font.weight: root.weight
                    font.pixelSize: letters.size
                    renderType: Text.CurveRendering
                    transform: Scale {
                        origin.x: sign.implicitWidth / 2
                        origin.y: sign.baselineOffset
                        xScale: Math.min(1, letter.room)
                        yScale: letter.high
                    }
                }
            }
        }
    }

    ShaderEffectSource {
        id: sheet

        sourceItem: letters
        visible: false
        smooth: true
        textureSize: Qt.size(root.abreast * root.across, root.deep * root.tall)
    }

    ShaderEffect {
        anchors.fill: parent
        blending: false

        property var had: root.second ? evenly.picture : oddly.picture
        property var has: root.second ? oddly.picture : evenly.picture
        property var letters: sheet
        property color ink: root.ink
        property color ground: root.ground
        property vector2d grid: Qt.vector2d(root.columns, root.rows)
        property vector2d tile: Qt.vector2d(root.across, root.tall)
        property vector2d sheetGrid: Qt.vector2d(root.abreast, root.deep)
        property real gap: root.gap
        property real drum: root.drum.length
        property real age: root.age
        property real most: root.most
        property real flap: root.flap
        property real last: root.last
        property real sweep: root.sweep
        property vector4d told: root.told

        fragmentShader: "qrc:/lw/view/screen_tiles.frag.qsb"
    }
}
