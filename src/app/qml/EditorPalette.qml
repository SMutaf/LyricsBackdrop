import QtQuick

// The editor's own colours and measurements, in one place.
//
// Not a theme and nothing to do with the lyrics: this is the furniture the
// editor is built out of, and the style document has no say in it. Keeping it
// here means a change to the look of the editor is a change to one file.
//
// Each component makes its own. It holds nothing but constants, so there is
// no reason for them to share one and no owner to argue about.
//
// Everything that uses one calls it `ui` and never `palette`. Every Item has
// a property of that name already, so inside a delegate the item's own would
// win and every colour would come out as nothing at all.
QtObject {
    // A mixing desk at night: dark blue-grey metal, silk-screened labels,
    // amber caps and LEDs. The editor is where the look of the music is
    // mixed, so it is drawn like the thing that mixes it.
    readonly property color window: "#10141a"
    readonly property color panel: "#161b23"
    readonly property color strip: "#1b212b"
    readonly property color raised: "#222a36"
    readonly property color hover: "#2b3544"
    readonly property color line: "#2d3644"
    readonly property color groove: "#07090c"

    readonly property color text: "#e7ecf3"
    readonly property color textDim: "#8f9aab"

    // The fader caps and the knobs.
    readonly property color accent: "#ffc23d"
    readonly property color accentDim: "#3b3018"

    // The lamps.
    readonly property color ledGreen: "#3dff7a"
    readonly property color ledRed: "#ff4d4d"
    readonly property color ledOff: "#28313e"

    // The little displays the values are read from.
    readonly property color lcd: "#06100a"
    readonly property color lcdText: "#79ffa1"
    readonly property string lcdFont: "Consolas"

    readonly property int radius: 6
    readonly property int gap: 14
    readonly property int pad: 16

    readonly property int fontSize: 13
    readonly property int smallFontSize: 11
    readonly property int titleFontSize: 15
}
