import QtQuick

// One theme, as a card.
//
// The picture on it is the real view, drawing this theme's document over the
// same placeholder song as the big preview, at the shape of the real screen.
// But only one at a time is ever live: a view per card, all moving at once,
// is what made the window stall. Each card draws itself once, a moment after
// the one before it, keeps that frame as a picture and lets the view go; the
// card under the mouse is the one that moves.
//
// And the picture is kept on disk, named after what the card shows, so the
// next time the gallery opens it is a picture from the start: no theme is
// started -- no shader compiled -- just to be looked at.
Item {
    id: root

    objectName: "themeCard"

    required property int index
    required property string name
    required property bool yours
    required property bool isCurrent

    // The theme's document, as the view reads one.
    required property var look

    // A name for what the card shows, the same every run for the same look.
    required property string previewKey

    // The picture shipped inside the application for this look, if there is
    // one: shown at once, with nothing drawn or read from disk for it.
    property string shippedPicture: ""

    signal clicked()

    readonly property int screenWidth: Math.max(1, preview.screenSize.width)
    readonly property int screenHeight: Math.max(1, preview.screenSize.height)

    readonly property real factor: width / root.screenWidth

    implicitHeight: thumbnail.height + strip.height + 2

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: ui.radius

        color: area.containsMouse ? ui.hover : ui.raised

        border.width: root.isCurrent ? 2 : 1
        border.color: root.isCurrent ? ui.accent : ui.line

        Behavior on color {
            ColorAnimation { duration: 90 }
        }
    }

    Rectangle {
        id: thumbnail

        x: 1
        y: 1
        width: parent.width - 2
        height: width * root.screenHeight / root.screenWidth

        color: "#000000"
        clip: true

        // The frame kept, under the live view while there is one.
        Image {
            id: picture

            anchors.fill: parent
            source: root.snapshot
            smooth: true
            mipmap: true
            asynchronous: true
            cache: false

            // Decoded at the size it is drawn at, not the size it was made at.
            sourceSize.width: Math.max(1, Math.round(thumbnail.width * 2))

        }

        Loader {
            id: view

            objectName: "cardView"

            width: root.screenWidth
            height: root.screenHeight

            // Live while the mouse is over it, and while a frame is being
            // taken of it.
            active: root.hovered || root.capturing

            transform: Scale {
                xScale: thumbnail.width / root.screenWidth
                yScale: thumbnail.width / root.screenWidth
            }

            // The view takes what it draws as a required property, so both
            // have to be supplied as the component is built.
            Component.onCompleted: setSource("qrc:/lw/view/LyricsView.qml",
                                             {"lyrics": preview.lyrics,
                                              "styleOverride": root.look,
                                              "drawsWallpaper": false})
        }
    }

    // --- the frame kept --------------------------------------------------------

    // The look steps only while it is drawn live here; the rest of the time
    // the card is a picture and the look rests.
    Binding {
        target: root.look
        property: "resting"
        value: !view.active
        when: root.look !== null && root.look !== undefined
    }

    readonly property bool hovered: area.containsMouse
    property bool capturing: false
    property var kept: null

    // Where the picture of this look is kept on disk, at the size of this
    // screen, or nothing when there is nowhere to keep it.
    readonly property string storedFile: {
        const folder = preview.previewFolder.toString();
        if (folder === "" || root.previewKey === "") {
            return "";
        }
        return folder + "/" + root.previewKey + "-" + root.screenWidth + "x"
               + root.screenHeight + ".png";
    }
    readonly property string storedUrl: root.storedFile

    // Whether a picture of this look is on disk already.
    readonly property bool stored: root.storedUrl !== "" && preview.isKept(root.storedUrl)

    // What the card shows: the shipped picture or the one on disk to begin
    // with, and the frame just taken once there is one.
    property url snapshot: root.shippedPicture !== "" ? root.shippedPicture
                           : root.stored              ? root.storedUrl
                                                      : ""

    // A look changed -- an edit, for the styles -- is another picture: the
    // shipped one or the one on disk if there is one, or one taken in turn.
    onStoredUrlChanged: {
        root.kept = null;
        if (root.shippedPicture !== "") {
            root.snapshot = root.shippedPicture;
        } else if (root.stored) {
            root.snapshot = root.storedUrl;
        } else {
            root.snapshot = "";
            again.restart();
        }
    }

    // Taken a moment after the view is made, so that whatever moves has
    // started to.
    function capture() {
        root.capturing = true;
        settle.restart();
    }

    Timer {
        id: settle

        interval: 900
        onTriggered: {
            if (view.item === null) {
                root.capturing = false;
                return;
            }

            const keepAs = root.storedFile;
            view.item.grabToImage(function(result) {
                root.kept = result;
                root.snapshot = result.url;
                root.capturing = false;

                if (keepAs !== "" && keepAs === root.storedFile) {
                    result.saveToFile(decodeURIComponent(keepAs.replace(/^file:\/\/\//, "")));
                }
            }, Qt.size(Math.max(1, Math.round(thumbnail.width * 2)),
                       Math.max(1, Math.round(thumbnail.height * 2))));
        }
    }

    // One card after another, not all at once.
    Timer {
        id: first

        interval: 250 + root.index * 220

        // Only when there is nothing shipped or on disk to show.
        running: root.shippedPicture === "" && !root.stored
        onTriggered: root.capture()
    }

    Timer {
        id: again

        // Staggered like the first time: an edit changes every card at once.
        interval: 500 + root.index * 220
        onTriggered: {
            if (root.hovered) {
                return;
            }
            root.capture();
        }
    }

    // Leaving it keeps the last frame it showed -- except where a picture
    // ships with it, which is the one to go back to.
    onHoveredChanged: {
        if (!root.hovered && root.shippedPicture === "" && root.snapshot.toString() !== "") {
            root.capture();
        }
    }

    Item {
        id: strip

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: thumbnail.bottom
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        height: 34

        Text {
            id: title

            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(0, parent.width - tag.width - 8)

            text: root.name
            elide: Text.ElideRight
            color: ui.text
            font.pixelSize: ui.fontSize
        }

        Text {
            id: tag

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter

            // Which of the two things worth knowing about a card: that it is
            // the look in use, or that it is one the user saved.
            text: root.isCurrent ? qsTr("in use") : (root.yours ? qsTr("yours") : "")
            color: root.isCurrent ? ui.accent : ui.textDim
            font.pixelSize: ui.smallFontSize
        }
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
