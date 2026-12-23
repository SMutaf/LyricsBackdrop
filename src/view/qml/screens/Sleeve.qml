import QtQuick
import QtQuick.Effects


// The record's cover, as sharp as the picture there is.
//
// The picture is kept at its own size and handed to the card with its smaller
// sizes, so it stays sharp however large it is drawn and does not shimmer as it
// moves. One that is too small to fill the room is not blown up: it is shown as
// large as it stays sharp, over itself out of focus. And the next one is faded in
// once it is all there, never a hole in between.
Item {
    id: root

    property url source
    property var tones
    // How many of the screen's pixels one unit is.
    property real pixel: 1

    readonly property bool shown: one.status === Image.Ready || two.status === Image.Ready

    // Which of the two is in front, and which is being filled.
    property bool second: false
    readonly property Item front: root.second ? two : one
    readonly property Item behind: root.second ? one : two

    onSourceChanged: root.load()
    Component.onCompleted: root.load()

    function load() {
        if (root.source.toString() === "") {
            arriving.stop();
            one.source = "";
            two.source = "";
        } else {
            arriving.complete();
            root.behind.source = root.source;
        }
    }

    // All there: it comes up over the old one, which is let go once covered.
    function bring(picture) {
        if (picture !== root.behind) {
            return;
        }
        root.second = !root.second;
        root.front.opacity = 0;
        arriving.restart();
    }

    NumberAnimation {
        id: arriving

        target: root.front
        property: "opacity"
        from: 0
        to: 1
        duration: 520
        easing.type: Easing.InOutCubic
        onFinished: root.behind.source = ""
    }

    clip: true

    // No cover: a plain sleeve with the record's label showing.
    Rectangle {
        anchors.fill: parent
        color: root.tones.mid
        visible: !root.shown

        Rectangle {
            anchors.centerIn: parent
            width: parent.height * 0.5
            height: width
            radius: width / 2
            color: root.tones.hot

            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.09
                height: width
                radius: width / 2
                color: root.tones.mid
            }
        }
    }

    component Picture: Item {
        id: side

        property alias source: image.source
        readonly property int status: image.status

        anchors.fill: parent
        visible: side.status === Image.Ready && opacity > 0
        z: side === root.front ? 1 : 0

        // How large it can be drawn before it goes soft.
        readonly property real sharp: image.implicitWidth * 1.5 / Math.max(0.01, root.pixel)
        readonly property bool small: image.implicitWidth > 0 && side.sharp < Math.min(root.width, root.height)

        Image {
            id: image

            anchors.fill: parent
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
            mipmap: true
            layer.enabled: side.small
            layer.effect: MultiEffect {
                blurEnabled: true
                blur: 1
                blurMax: 64
                blurMultiplier: 1.5
                brightness: -0.12
                autoPaddingEnabled: false
            }
        }

        Shade {
            anchors.fill: whole
            visible: side.small
            soft: 40
            tone: Qt.alpha(root.tones.deep, 0.55)
        }

        Image {
            id: whole

            anchors.centerIn: parent
            width: Math.min(side.sharp, root.height * 0.72, root.width * 0.72)
            height: width
            visible: side.small
            source: side.small ? image.source : ""
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: false
            mipmap: true
        }
    }

    Picture {
        id: one
        onStatusChanged: if (status === Image.Ready) { root.bring(one); }
    }

    Picture {
        id: two
        onStatusChanged: if (status === Image.Ready) { root.bring(two); }
    }
}
