import QtQuick

import "screens"
import "screens/screens.js" as Screens

// A screen: the whole display given to the song that is playing, its line and,
// on some, the time.
//
// Everything is laid out on a stage 1080 units high and shown at whatever size
// the display is, so a screen looks the same on every one of them and its type
// and pictures are as sharp as that display can show them. A wider display is a
// wider stage, not a stretched one.
Item {
    id: root

    required property var lyrics

    // Which screen, by its name in the settings.
    property string look: "belt"

    // What the user has chosen about the screens that can be changed, by the
    // name of each.
    property var options: ({})

    // Whether anybody can see it.
    property bool running: true
    property real offsetMs: 0
    property var pinnedTime: null

    // Drawn for a picture that stands still: what goes by, or comes a word at a time, is
    // set as a whole.
    property bool posed: false

    // How many pixels of the display one of this item's is, for a preview that
    // is drawn at the size of the screen and shown smaller.
    property real sharpness: 1

    // A window gives its width before its height as it opens. Until it has both
    // the stage is the usual one, so that nothing is laid out for a display with
    // no height to it.
    readonly property bool sized: width > 0 && height > 0
    readonly property real unit: root.sized ? Math.max(0.01, Math.min(width / 1920, height / 1080)) : 1

    // A cover and its colours to show for a song that has none, which is how
    // the window's own sample song has one.
    property url sampleArt
    property var samplePalette: []

    // What a screen is drawn from, for whoever steps it by hand.
    readonly property alias song: state

    clip: true

    Rectangle {
        anchors.fill: parent
        color: "black"
    }

    ScreenSong {
        id: state

        lyrics: root.lyrics
        running: root.running
        offsetMs: root.offsetMs
        pinnedTime: root.pinnedTime
        posed: root.posed
        sampleArt: root.sampleArt
        samplePalette: root.samplePalette
        options: Screens.optionsOf(root.drawn, root.options, state.tones, state.night, root.plain)
        wide: root.sized ? Math.max(1920, 1080 * root.width / root.height) : 1920
        high: root.sized ? Math.max(1080, 1920 * root.height / root.width) : 1080
        pixel: root.unit * root.sharpness
    }

    Item {
        id: stage

        width: state.wide
        height: state.high
        transform: Scale { xScale: root.unit; yScale: root.unit }

        Loader {
            id: screen

            objectName: "screen"
            anchors.fill: parent

            onLoaded: { state.lead = item.lead !== undefined ? item.lead : 0.1; arriving.restart(); }
        }
    }

    NumberAnimation {
        id: arriving

        target: screen
        property: "opacity"
        from: 0
        to: 1
        duration: 260
        easing.type: Easing.OutCubic
    }

    // Without a graphics card to draw it, a screen that needs one gives way to
    // the plainest of them rather than being half there.
    readonly property bool plain: GraphicsInfo.api === GraphicsInfo.Software
    readonly property var chosen: Screens.all[Screens.indexOf(root.look)]
    readonly property var drawn: root.plain && root.chosen.shaded === true ? Screens.all[Screens.indexOf("side")] : root.chosen
    readonly property string file: root.drawn.name

    function show() { screen.setSource("screens/" + root.file + ".qml", { "s": state }); }

    onFileChanged: root.show()
    Component.onCompleted: root.show()
}
