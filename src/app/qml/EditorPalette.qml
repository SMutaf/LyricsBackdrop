import QtQuick

// The editor's own colours and measurements, in one place.
//
// Not a theme and nothing to do with the lyrics: this is the furniture the
// editor is built out of, and the style document has no say in it. Keeping it
// here means a change to the look of the editor is a change to one file.
//
// Each component makes its own. It holds nothing but constants and the one
// question of which mode the window is in, so there is no reason for them to
// share one and no owner to argue about.
//
// Everything that uses one calls it `ui` and never `palette`. Every Item has
// a property of that name already, so inside a delegate the item's own would
// win and every colour would come out as nothing at all.
QtObject {
    // Pulsar: ink and paper. Thin rules, small monospaced labels, one colour
    // for what is on, and a stack of sound lines across the top drawn from
    // what is playing. Light and dark are the same window with the ink and
    // the paper swapped, the way a site's two modes are. The dark paper is a
    // warm charcoal rather than black: black around a bright preview was too
    // heavy to sit in front of for long.
    //
    // "system" follows the desktop, and a desktop that will not say is dark,
    // which is what the window was before it had a choice.
    readonly property string mode: typeof settings !== "undefined" && settings !== null
                                   ? settings.editorMode : "system"
    readonly property bool dark: mode === "dark"
                                 || (mode !== "light" && Qt.styleHints.colorScheme !== Qt.ColorScheme.Light)

    // Surfaces, back to front.
    readonly property color window: dark ? "#262624" : "#f5f5f3"
    readonly property color panel: dark ? "#2b2a28" : "#fafaf8"
    readonly property color strip: dark ? "#262624" : "#f5f5f3"
    readonly property color raised: dark ? "#30302e" : "#fafaf8"
    readonly property color hover: dark ? "#363532" : "#ebebe8"
    readonly property color selected: dark ? "#3a3936" : "#ebebe8"
    readonly property color field: dark ? "#1f1e1d" : "#f0f0ed"
    readonly property color line: dark ? "#3a3936" : "#e2e2de"
    // Round a button, which has to be seen on the stage as well.
    readonly property color edge: dark ? "#3a3936" : "#c8c7c1"

    // The stage: the preview and the gallery under it, one room a shade
    // darker than the window so what is on show stands out of it. Nearly
    // free of tint, so the colours on the wallpaper read as what they are.
    readonly property color stage: dark ? "#1b1a19" : "#e4e3df"

    // The track a slider runs along. Dark enough against the panel to be
    // seen as a control, not as decoration.
    readonly property color track: dark ? "#75736d" : "#8a8a8a"

    readonly property color text: dark ? "#f5f4ef" : "#0a0a0a"
    readonly property color textDim: dark ? "#a3a19a" : "#6b6b6b"

    // The one colour for what is on: the ink itself.
    readonly property color accent: text
    readonly property color inkOnAccent: dark ? "#262624" : "#fafaf8"
    readonly property color accentDim: dark ? "#4a4945" : "#d6d6d2"

    // Kept for the few places that still mean a state rather than a mode.
    readonly property color ledGreen: dark ? "#5be38c" : "#1f9d55"
    readonly property color ledAmber: dark ? "#ffc23d" : "#d99a06"
    readonly property color ledRed: dark ? "#ff5f56" : "#e0443a"
    readonly property color ledOff: dark ? "#4a4945" : "#d6d6d2"

    // The value readouts: no longer little displays, just the field colour
    // and the ink, in the monospaced face.
    readonly property color lcd: field
    readonly property color lcdText: text
    readonly property string lcdFont: monoFont
    readonly property string monoFont: Qt.platform.os === "windows" ? "Consolas" : "monospace"
    readonly property real labelSpacing: 1.2

    readonly property int radius: 4
    readonly property int gap: 14
    readonly property int pad: 16

    readonly property int fontSize: 13
    readonly property int smallFontSize: 11
}
