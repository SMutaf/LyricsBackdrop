import QtQuick

// The cover's five colours run together, each keeping to its own side: the
// gradient card's face, and, very small, what it throws on the wallpaper.
ShaderEffect {
    id: field

    // Lightest first.
    property var tones: []

    property real drift: 0
    property real swell: 0
    property real held: 1
    property real grain: 1

    // Rich enough to be a colour and light enough not to be a hole.
    function shown(index) {
        const tone = field.tones[index];
        if (tone === undefined) {
            return Qt.color("#5b6b8c");
        }
        return Qt.hsla(Math.max(0, tone.hslHue), Math.min(1, tone.hslSaturation * 1.3),
                       Math.max(0.24, Math.min(0.62, tone.hslLightness)), 1);
    }

    property color c0: field.shown(0)
    property color c1: field.shown(1)
    property color c2: field.shown(2)
    property color c3: field.shown(3)
    property color c4: field.shown(4)

    fragmentShader: "qrc:/lw/view/card_field.frag.qsb"
}
