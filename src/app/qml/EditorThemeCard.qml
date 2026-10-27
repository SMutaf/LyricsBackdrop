import QtQuick

// One theme, as a card.
//
// The picture on it is not a picture: it is the real view, drawing this
// theme's document over the same placeholder song as the big preview, at the
// shape of the real screen. A card is therefore never out of date with what
// choosing it would do, and it moves when the words move.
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

        Loader {
            objectName: "cardView"

            width: root.screenWidth
            height: root.screenHeight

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
