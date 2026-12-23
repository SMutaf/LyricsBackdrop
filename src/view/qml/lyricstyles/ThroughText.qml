import QtQuick
import "linestyle.js" as LineStyle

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
    // What windows are cut into, for them to stand apart from.
    property color plate: "black"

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
        // No larger than lets the longest word fit across: the text's
        // fitting only breaks between words, so a word wider than the
        // box ran out past its side.
        TextMetrics {
            id: labelWidest
            text: LineStyle.longestPiece(through.text)
            font.family: label.font.family
            font.weight: label.font.weight
            font.capitalization: label.font.capitalization
            font.letterSpacing: label.font.letterSpacing
            font.pixelSize: 100
        }
        font.pixelSize: LineStyle.wordCap(Math.max(8, Math.round(height * 0.9)), labelWidest.advanceWidth, width)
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
    // could have changed: when anything it sits in moves, which is what
    // dragging the box in the settings does, so the letters turn the colours
    // of what they are over while they are carried rather than only once
    // they are put down. Nothing is asked between moves.
    property rect region: Qt.rect(0, 0, 1, 1)

    function measure() {
        if (through.ground === null || through.width <= 0 || through.height <= 0) {
            return;
        }
        const at = through.ground.mapFromItem(through, 0, 0);
        through.region = Qt.rect(at.x, at.y, through.width, through.height);
    }

    // The items this sits in, each told to say when it moves.
    property var watched: []

    function unwatch() {
        for (const item of through.watched) {
            item.xChanged.disconnect(through.measure);
            item.yChanged.disconnect(through.measure);
            item.scaleChanged.disconnect(through.measure);
            item.parentChanged.disconnect(through.watch);
        }
        through.watched = [];
    }

    function watch() {
        through.unwatch();
        const items = [];
        for (let item = through; item !== null; item = item.parent) {
            item.xChanged.connect(through.measure);
            item.yChanged.connect(through.measure);
            item.scaleChanged.connect(through.measure);
            item.parentChanged.connect(through.watch);
            items.push(item);
        }
        through.watched = items;
        through.measure();
    }

    onWidthChanged: through.measure()
    onHeightChanged: through.measure()
    onTextChanged: through.measure()
    onGroundChanged: through.measure()
    Component.onCompleted: through.watch()
    Component.onDestruction: through.unwatch()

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
        property color plate: through.plate

        fragmentShader: "qrc:/lw/view/text_through.frag.qsb"
    }
}
