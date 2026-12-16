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
        if (!root.host.animationsEnabled || root.words.durationMs <= 0) {
            root.shown = root.currentText;
            root.lit = 1;
            return;
        }
        strike.restart();
    }

    Component.onCompleted: root.shown = root.currentText

    SequentialAnimation {
        id: strike

        NumberAnimation { target: root; property: "lit"; to: 0; duration: 120; easing.type: Easing.InQuad }
        ScriptAction { script: root.shown = root.currentText }
        PauseAnimation { duration: Math.max(80, Math.round(root.words.durationMs * 0.35)) }
        PropertyAction { target: root; property: "lit"; value: 0.85 }
        PauseAnimation { duration: 60 }
        PropertyAction { target: root; property: "lit"; value: 0.1 }
        PauseAnimation { duration: 90 }
        PropertyAction { target: root; property: "lit"; value: 1 }
        PauseAnimation { duration: 50 }
        PropertyAction { target: root; property: "lit"; value: 0.35 }
        PauseAnimation { duration: 70 }
        NumberAnimation { target: root; property: "lit"; to: 1; duration: 140 }
    }

    readonly property var tubeWords: root.words
                                     ? Object.assign({}, root.words, { textEffect: "none" }) : null

    // The glass.
    StyledLine {
        id: glass

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter
        words: root.tubeWords
        text: root.shown
        color: root.onPaper ? Qt.rgba(0, 0, 0, 0.08) : Qt.rgba(0.75, 0.75, 0.8, 0.16)
        pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale * 1.15)
    }

    // The gas, lit.
    StyledLine {
        id: tube

        anchors.fill: glass
        words: root.tubeWords
        text: root.shown
        color: root.onPaper ? Qt.hsla(root.gas.hslHue, 0.85, 0.42, 1) : Qt.tint(root.gas, Qt.rgba(1, 1, 1, 0.55))
        pixelSize: glass.pixelSize
        visible: false
    }

    MultiEffect {
        anchors.fill: tube
        source: tube
        opacity: root.lit
        visible: root.lit > 0.01

        shadowEnabled: true
        shadowColor: root.gas
        shadowBlur: 1.0
        shadowOpacity: 1.0
        shadowHorizontalOffset: 0
        shadowVerticalOffset: 0
        autoPaddingEnabled: true
    }

    // A second, wider glow for the haze round the sign.
    MultiEffect {
        anchors.fill: tube
        source: tube
        z: -1
        opacity: root.lit * 0.55
        visible: root.lit > 0.01

        blurEnabled: true
        blur: 1.0
        blurMax: 48
        colorization: 1.0
        colorizationColor: root.gas
        autoPaddingEnabled: true
    }
}
