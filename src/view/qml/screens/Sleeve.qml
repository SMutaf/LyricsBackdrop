import QtQuick

// The cover of the song that is on, drawn in one way or another, and the next one
// faded in over it once it is all there: never a hole in between.
//
// How it is drawn is given: something with a source, that says how its loading goes
// in its status and draws a plain sleeve when it has no source.
Item {
    id: root

    property url source
    required property Component picture
    // Whether a new one hides the old one whole. One of another shape does not, and
    // the old one has to go as it comes.
    property bool covers: true

    // How wide the one in front is, for what stands beside it.
    readonly property real across: root.front !== null && root.front.item !== null
                                   && root.front.item.across !== undefined ? root.front.item.across : root.height

    // The one that is seen, and the one it takes over from while it comes.
    property Item front: null
    property Item leaving: null
    property real come: 1

    onSourceChanged: root.load()
    Component.onCompleted: root.load()

    function other() { return root.front === one ? two : one; }

    function load() {
        arriving.stop();
        root.come = 1;
        root.leaving = null;
        if (root.source.toString() === "") {
            root.front = none;
            one.cover = "";
            two.cover = "";
        } else {
            // Emptied first: the same one again would not be loaded again.
            root.other().cover = "";
            root.other().cover = root.source;
        }
    }

    function told(side) {
        if (side !== root.other() || side.cover.toString() === "") {
            return;
        }
        if (side.status === Image.Ready) {
            root.leaving = root.front;
            root.front = side;
            root.come = 0;
            arriving.restart();
        } else if (side.status === Image.Error && root.front === null) {
            root.front = none;
        }
    }

    NumberAnimation {
        id: arriving

        target: root
        property: "come"
        from: 0
        to: 1
        duration: 520
        easing.type: Easing.InOutCubic
        onFinished: {
            // Let go once it is covered.
            const gone = root.leaving;
            root.leaving = null;
            if (gone !== null && gone !== none) {
                gone.cover = "";
            }
        }
    }

    component Side: Loader {
        id: side

        property url cover
        readonly property int status: side.item !== null ? side.item.status : Image.Null

        anchors.fill: parent
        sourceComponent: root.picture
        opacity: side === root.front ? root.come : side !== root.leaving ? 0 : root.covers ? 1 : 1 - root.come
        visible: side === root.front || side === root.leaving
        z: side === root.front ? 1 : 0

        onLoaded: side.item.source = Qt.binding(() => side.cover)
    }

    Side { id: none; active: root.front === none || root.leaving === none }
    Side { id: one; onStatusChanged: root.told(one) }
    Side { id: two; onStatusChanged: root.told(two) }
}
