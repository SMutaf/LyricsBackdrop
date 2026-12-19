import QtQuick
import QtQuick.Effects

// The line being sung as a neon sign: a bright core in the tube's colour
// gone almost white, a wide glow round it, and behind them the glass of the
// tube itself, faint, which is all that shows while the sign is off.
//
// A line changes the way a sign does: the lit line goes out, the tubes of the
// new one are there unlit for a moment, and then they strike -- a couple of
// stutters before they hold. Once lit nothing moves, so a sign left on costs
// nothing.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    readonly property string currentText: {
        if (!root.lyrics) {
            return "";
        }
        const index = Math.max(0, root.lyrics.activeLineIndex);
        return index < root.lyrics.lines.length ? root.lyrics.lines[index] : "";
    }

    // The gas's colour: the line's, or a neon pink where the line is white
    // or grey and would glow as nothing in particular.
    readonly property color gas: {
        const c = root.host ? root.host.activeColor : Qt.rgba(1, 1, 1, 1);
        return c.hslSaturation < 0.18 ? "#ff3fbf" : Qt.hsla(c.hslHue, Math.max(0.7, c.hslSaturation), 0.58, 1);
    }

    // Words on paper -- a light card, whose ink is dark -- have no dark
    // behind them for a glow to show against: the tube is drawn in the gas's
    // own deep colour there, rather than gone almost white.
    readonly property bool onPaper: root.host !== null && root.host.activeColor.hslLightness < 0.45

    property string shown: ""
    property real lit: 1

    onCurrentTextChanged: {
        if (!root.host.moves || root.words.durationMs <= 0) {
            strike.stop();
            root.shown = root.currentText;
            root.lit = 1;
            return;
        }
        strike.restart();
    }

    Component.onCompleted: root.shown = root.currentText

    // Out, a moment dark with the new tubes there unlit, then the strike: a
    // couple of uneven catches, and then it holds. A sign that is working
    // does not flicker once it is lit, so this is the only movement it has.
    readonly property real pace: root.host ? root.host.paceFor(700) : 1

    SequentialAnimation {
        id: strike

        NumberAnimation { target: root; property: "lit"; to: 0; duration: 110 * root.pace; easing.type: Easing.InQuad }
        ScriptAction { script: root.shown = root.currentText }
        PauseAnimation { duration: 120 * root.pace }
        PropertyAction { target: root; property: "lit"; value: 0.7 }
        PauseAnimation { duration: 50 * root.pace }
        PropertyAction { target: root; property: "lit"; value: 0.05 }
        PauseAnimation { duration: 110 * root.pace }
        PropertyAction { target: root; property: "lit"; value: 0.9 }
        PauseAnimation { duration: 40 * root.pace }
        PropertyAction { target: root; property: "lit"; value: 0.3 }
        PauseAnimation { duration: 70 * root.pace }
        NumberAnimation { target: root; property: "lit"; to: 1; duration: 200 * root.pace; easing.type: Easing.OutQuad }
    }

    // A tube is a heavier stroke than type: the gas needs something to glow
    // in.
    readonly property var tubeWords: root.words
                                     ? Object.assign({}, root.words, {
                                         textEffect: "none",
                                         fontWeight: Math.max(650, root.words.fontWeight)
                                     }) : null

    // The glass.
    StyledLine {
        id: glass

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter
        words: root.tubeWords
        text: root.shown
        weight: root.tubeWords.fontWeight
        color: root.onPaper ? Qt.rgba(0, 0, 0, 0.08) : Qt.rgba(0.75, 0.75, 0.8, 0.14)
        pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale * 1.15)
        // Room for the glow round the letters as well as the letters.
        room: root.height * 0.82
    }

    // The gas, lit: the core, the gas gone almost white where it is
    // brightest. Drawn only through the light below.
    StyledLine {
        id: tube

        anchors.fill: glass
        words: root.tubeWords
        text: root.shown
        weight: root.tubeWords.fontWeight
        color: root.onPaper ? Qt.hsla(root.gas.hslHue, 0.85, 0.42, 1) : Qt.tint(root.gas, Qt.rgba(1, 1, 1, 0.7))
        pixelSize: glass.pixelSize
        room: glass.room
        visible: false
    }

    // The core, with the glow on the glass close round it: strong, and the
    // gas's own colour.
    MultiEffect {
        anchors.fill: tube
        source: tube
        opacity: root.lit
        visible: root.lit > 0.01

        shadowEnabled: true
        shadowColor: root.gas
        shadowBlur: 0.35
        shadowOpacity: 1.0
        shadowHorizontalOffset: 0
        shadowVerticalOffset: 0
        autoPaddingEnabled: true
    }

    // The haze round the sign: wide and fainter.
    MultiEffect {
        anchors.fill: tube
        source: tube
        z: -1
        opacity: root.lit * 0.6
        visible: root.lit > 0.01

        blurEnabled: true
        blur: 1.0
        blurMax: 48
        colorization: 1.0
        colorizationColor: root.gas
        autoPaddingEnabled: true
    }
}
