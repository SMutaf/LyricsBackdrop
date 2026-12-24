import QtQuick
import "picture_turns.js" as Turns
import "screen_sample.js" as Sample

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

    // Whether the look shows what is behind it, and so is drawn over a picture.
    property bool showsBehind: false

    // What it is called to somebody who hears the window.
    property string says: root.name

    signal clicked()

    readonly property int screenWidth: Math.max(1, preview.screenSize.width)
    readonly property int screenHeight: Math.max(1, preview.screenSize.height)

    readonly property real factor: width / root.screenWidth

    implicitHeight: thumbnail.height + 2

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: ui.radius

        color: "#000000"
    }

    Rectangle {
        id: thumbnail

        x: 1
        y: 1
        width: parent.width - 2
        height: width * root.screenHeight / root.screenWidth

        color: "#000000"
        clip: true

        // The frame kept. It goes as the live view comes: what the view
        // draws lets it through, and the words were written over themselves.
        Image {
            id: picture

            objectName: "cardPicture"

            anchors.fill: parent
            source: root.snapshot
            smooth: true
            mipmap: true
            asynchronous: true
            cache: false

            // Decoded at the size it is drawn at, not the size it was made at.
            sourceSize.width: Math.max(1, Math.round(thumbnail.width * 2))

            opacity: view.item === null ? 1 : 0

            Behavior on opacity {
                NumberAnimation { duration: 120 }
            }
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
            // The shaders and the ink worked out at the size the card shows
            // them, twice over for a sharp picture, rather than at the size
            // of the screen: the words still laid out as on the screen.
            Component.onCompleted: setSource("qrc:/lw/view/LyricsView.qml",
                                             {"lyrics": preview.lyrics,
                                              "styleOverride": root.look,
                                              "drawsWallpaper": false,
                                              "sampleArt": Sample.art, "samplePalette": Sample.palette,
                                              "standIn": root.showsBehind ? Sample.art : "",
                                              "drawScale": Math.min(1, Math.max(0.1,
                                                  thumbnail.width * 2 / root.screenWidth))})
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
        if (root.shippedPicture !== "") {
            root.kept = null;
            root.snapshot = root.shippedPicture;
        } else if (root.stored) {
            root.snapshot = root.storedUrl;
        } else {
            // The old picture stays until the new one is taken: a card gone
            // black for a moment, a gallery of them at once, read as the
            // window breaking.
            again.restart();
        }
    }

    // Taken in turn with the other cards, and a moment after the view is
    // made, so that whatever moves has started to.
    function capture() {
        Turns.ask(root);
    }

    function startPicture() {
        root.capturing = true;
        settle.interval = 900;
        settle.restart();
        giveUp.restart();
    }

    function finishPicture() {
        giveUp.stop();
        root.capturing = false;
        Turns.done(root);
    }

    // A line that comes while the picture is waited for is given time to
    // arrive: many of the styles go dark on the way from one to the next, and
    // a picture taken there shows nothing.
    Connections {
        target: preview.lyrics
        enabled: root.capturing

        function onActiveLineChanged() {
            if (settle.running) {
                settle.interval = 1700;
                settle.restart();
            }
        }
    }

    // A picture that never comes -- the window put away while it was being
    // taken -- must not keep every other card waiting behind it.
    Timer {
        id: giveUp

        interval: 4000
        onTriggered: root.finishPicture()
    }

    Component.onDestruction: Turns.done(root)

    Timer {
        id: settle

        interval: 900
        onTriggered: {
            if (view.item === null) {
                root.finishPicture();
                return;
            }

            const keepAs = root.storedFile;
            view.item.grabToImage(function(result) {
                root.kept = result;
                root.snapshot = result.url;
                root.finishPicture();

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

    // The name, inside the picture: a band of shade along the bottom with
    // the name on it, low enough to stay clear of the words, which the view
    // keeps to the middle of the screen. In front of the picture, under the
    // frame, so the ring of the one in use is never covered.
    Rectangle {
        id: strip

        x: thumbnail.x
        width: thumbnail.width
        height: Math.max(26, Math.round(thumbnail.height * 0.3))
        anchors.bottom: thumbnail.bottom

        gradient: Gradient {
            GradientStop { position: 0.0; color: "#00000000" }
            GradientStop { position: 0.5; color: "#73000000" }
            GradientStop { position: 1.0; color: "#c7000000" }
        }

        Text {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            anchors.bottomMargin: 7

            text: root.name
            elide: Text.ElideRight
            color: "#ffffff"
            font.pixelSize: ui.smallFontSize + 1
            font.weight: Font.DemiBold
        }
    }

    // Which of the two things worth knowing about a card: that it is the
    // look in use, or that it is one the user saved. A small tag in the
    // corner rather than words beside the name.
    Rectangle {
        anchors.top: thumbnail.top
        anchors.right: thumbnail.right
        anchors.margins: 7

        width: tag.implicitWidth + 14
        height: 18
        radius: 9
        visible: root.isCurrent || root.yours

        color: root.isCurrent ? "#f5f4ef" : "#99000000"

        Text {
            id: tag

            anchors.centerIn: parent
            text: root.isCurrent ? qsTr("In use") : qsTr("Yours")
            color: root.isCurrent ? "#1b1a19" : "#ffffff"
            font.family: ui.monoFont
            font.pixelSize: 9
            font.capitalization: Font.AllUppercase
            font.letterSpacing: 1
        }
    }

    // Whatever else a card has to say of what it shows, on the picture and
    // under the frame.
    property alias marks: marks.data

    Item {
        id: marks

        anchors.fill: thumbnail
    }

    // The frame, over everything: a hairline, or the ink round the one in
    // use.
    Rectangle {
        anchors.fill: parent
        radius: ui.radius
        color: "transparent"

        border.width: root.isCurrent ? 2 : 1
        border.color: root.isCurrent ? ui.accent : (area.containsMouse ? ui.textDim : ui.line)
    }

    EditorPress {
        id: area

        anchors.fill: parent
        says: root.says
        choice: true
        current: root.isCurrent
        clear: -3
        onClicked: root.clicked()
    }
}
