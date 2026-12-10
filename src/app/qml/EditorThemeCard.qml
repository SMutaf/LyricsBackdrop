import QtQuick

// One theme, as a card.
//
// The picture on it is the real view, drawing this theme's document over the
// same placeholder song as the big preview, at the shape of the real screen.
// But only one at a time is ever live: a view per card, all moving at once,
// is what made the window stall. Each card draws itself once, a moment after
// the one before it, keeps that frame as a picture and lets the view go; the
// card under the mouse is the one that moves.
Item {
    id: root

    objectName: "themeCard"

    required property int index
    required property string name
    required property bool yours
    required property bool isCurrent

    // The theme's document, as the view reads one.
    required property var look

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
            anchors.fill: parent
            source: root.snapshot
            smooth: true
            mipmap: true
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
                                              "styleOverride": root.look})
        }
    }

    // --- the frame kept --------------------------------------------------------

    readonly property bool hovered: area.containsMouse
    property bool capturing: false
    property url snapshot
    property var kept: null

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

            view.item.grabToImage(function(result) {
                root.kept = result;
                root.snapshot = result.url;
                root.capturing = false;
            }, Qt.size(Math.max(1, Math.round(thumbnail.width * 2)),
                       Math.max(1, Math.round(thumbnail.height * 2))));
        }
    }

    // One card after another, not all at once.
    Timer {
        id: first

        interval: 250 + root.index * 220
        running: true
        onTriggered: root.capture()
    }

    // When what the card shows changes, a new frame -- unless it is live,
    // when the change is already on it.
    Connections {
        target: root.look
        ignoreUnknownSignals: true

        function onChanged() {
            again.restart();
        }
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

    // Leaving it keeps the last frame it showed.
    onHoveredChanged: {
        if (!root.hovered && root.snapshot.toString() !== "") {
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
