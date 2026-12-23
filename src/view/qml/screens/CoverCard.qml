import QtQuick

// The cover as it is and whole, a square one or a wide one, as large as it goes into
// the room it is given. With an edge of paper round it, or a shadow, where it is asked
// to have one.
Item {
    id: root

    property url source
    required property var tones

    property real edge: 0
    property color paper: "white"
    property color shade: "transparent"
    property real soft: 26
    property real drop: 10
    // At the left of the room rather than in the middle of it.
    property bool toLeft: false

    readonly property int status: image.status
    readonly property bool there: image.status === Image.Ready

    // A cover is a square or the picture of a video. Anything longer is cut.
    readonly property real shape: root.there && image.implicitHeight > 0
                                  ? Math.max(0.6, Math.min(2, image.implicitWidth / image.implicitHeight)) : 1
    readonly property real across: Math.min(root.width, root.height * root.shape)

    Item {
        id: card

        x: root.toLeft ? 0 : (root.width - width) / 2
        y: (root.height - height) / 2
        width: root.across
        height: root.across / root.shape

        Shade {
            anchors.fill: parent
            anchors.margins: -root.edge
            visible: root.shade.a > 0
            soft: root.soft
            drop: root.drop
            tone: root.shade
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: -root.edge
            visible: root.edge > 0
            color: root.paper
        }

        CoverPlain {
            anchors.fill: parent
            visible: !root.there
            tones: root.tones
        }

        Image {
            id: image

            anchors.fill: parent
            source: root.source
            visible: root.there
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
            // Kept at its own size and handed to the card with its smaller sizes, so
            // it stays sharp at any and does not shimmer.
            mipmap: true
        }
    }
}
