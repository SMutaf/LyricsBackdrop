import QtQuick

// Words whose letters show the wallpaper behind them: lifted, as windows cut
// into a plate, or turned inside out, so they always stand apart from what
// they are over (text_through.frag).
//
// The words are laid out here like any others and drawn only as a mask.
// Where nothing can run the shader, or there is no wallpaper to read, they
// are drawn plainly in the colour given instead.
Item {
    id: through

    property string text
    property Item ground: null
    // 0 for windows into the wallpaper, 1 for the wallpaper inverted.
    property real mode: 0
    property real lift: 1.7
    property color plainColor: "white"

    property string family: "Oswald"
    property int weight: Font.Bold
    property int alignment: Text.AlignHCenter
    property int rows: 3

    readonly property bool shaded: through.ground !== null && GraphicsInfo.api !== GraphicsInfo.Software
                                   && effect.status !== ShaderEffect.Error

    Text {
        id: label
        objectName: "lineLabel"

        anchors.fill: parent
        text: through.text
        color: through.shaded ? "white" : through.plainColor

        wrapMode: Text.WordWrap
        maximumLineCount: through.rows
        fontSizeMode: Text.Fit
        minimumPixelSize: 8
        font.pixelSize: Math.max(8, Math.round(height * 0.9))
        font.family: through.family
        font.weight: through.weight
        font.capitalization: Font.AllUppercase
        lineHeight: 0.92
        horizontalAlignment: through.alignment
        verticalAlignment: Text.AlignVCenter
    }

    ShaderEffectSource {
        id: words
        sourceItem: label
        hideSource: through.shaded
        visible: false
    }

    // Where this sits over the wallpaper. Worked out again whenever it
    // could have changed, and now and then besides, because the box can be
    // dragged and nothing says so here.
    property rect region: Qt.rect(0, 0, 1, 1)

    function measure() {
        if (through.ground === null || through.width <= 0 || through.height <= 0) {
            return;
        }
        const at = through.ground.mapFromItem(through, 0, 0);
        through.region = Qt.rect(at.x, at.y, through.width, through.height);
    }

    onWidthChanged: through.measure()
    onHeightChanged: through.measure()
    onTextChanged: through.measure()
    Component.onCompleted: through.measure()

    Timer {
        interval: 1000
        repeat: true
        running: through.shaded && through.visible
        onTriggered: through.measure()
    }

    ShaderEffectSource {
        id: behind
        sourceItem: through.ground
        sourceRect: through.region
        visible: false
    }

    ShaderEffect {
        id: effect

        anchors.fill: parent
        visible: through.shaded

        property var ground: behind
        property var mask: words
        property real mode: through.mode
        property real lift: through.lift

        fragmentShader: "qrc:/lw/view/text_through.frag.qsb"
    }
}
