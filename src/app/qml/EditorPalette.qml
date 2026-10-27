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
    readonly property color window: "#12141a"
    readonly property color panel: "#191c24"
    readonly property color raised: "#222734"
    readonly property color hover: "#2a3140"
    readonly property color line: "#2b3240"

    readonly property color text: "#e9ecf3"
    readonly property color textDim: "#98a1b3"

    readonly property color accent: "#6f9bff"
    readonly property color accentDim: "#2b3a5c"

    readonly property int radius: 10
    readonly property int gap: 14
    readonly property int pad: 16

    readonly property int fontSize: 13
    readonly property int smallFontSize: 11
    readonly property int titleFontSize: 15
}
