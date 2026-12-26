import QtQuick

import "screen_sample.js" as Sample

// One screen in the gallery: its picture, the screen itself while the mouse is
// over it, and its name underneath, since a screen may have words anywhere.
Item {
    id: root

    objectName: "screenCard"

    required property string look
    required property string name
    property bool isCurrent: false
    property bool live: true
    // Whether it follows each word as it is sung: every one does until it is told not to.
    readonly property bool followsWords: (settings.screenOptions[root.look] || ({})).words !== false

    signal clicked()
    signal opened()

    implicitHeight: frame.height + 24

    EditorPalette { id: ui }

    Rectangle {
        id: thumbnail

        anchors.fill: frame
        anchors.margins: 1
        color: "#000000"
        clip: true

        Image {
            anchors.fill: parent
            source: "qrc:/lw/app/previews/screens/" + root.look + ".jpg"
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            mipmap: true
            sourceSize.width: Math.max(1, Math.round(thumbnail.width * 2))
        }

        Loader {
            id: view

            anchors.fill: parent
            active: area.containsMouse && root.live
            onActiveChanged: root.start()
            Component.onCompleted: root.start()
        }

        EditorWordMark {
            x: 6
            y: 6
            visible: root.followsWords
            open: area.containsMouse
        }

        Rectangle {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 6
            width: tag.implicitWidth + 14
            height: 18
            radius: 9
            visible: root.isCurrent
            color: "#f5f4ef"

            Text {
                id: tag

                anchors.centerIn: parent
                text: qsTr("In use")
                color: "#1b1a19"
                font.family: ui.monoFont
                font.pixelSize: 9
                font.capitalization: Font.AllUppercase
                font.letterSpacing: 1
            }
        }
    }

    function start() {
        if (view.active) {
            view.setSource("qrc:/lw/view/ScreenView.qml",
                           {"lyrics": preview.lyrics, "look": root.look,
                            "options": settings.screenOptions,
                            "sampleArt": Sample.art, "samplePalette": Sample.palette});
        }
    }

    Rectangle {
        id: frame

        width: parent.width
        height: Math.round(width * Math.max(1, preview.screenSize.height) / Math.max(1, preview.screenSize.width))
        radius: ui.radius
        color: "transparent"
        border.width: root.isCurrent ? 2 : 1
        border.color: root.isCurrent ? ui.accent : (area.containsMouse ? ui.textDim : ui.line)
    }

    Text {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 2
        anchors.top: frame.bottom
        anchors.topMargin: 5

        text: root.name
        elide: Text.ElideRight
        color: root.isCurrent ? ui.text : ui.textDim
        font.pixelSize: ui.smallFontSize + 1
        font.weight: root.isCurrent ? Font.DemiBold : Font.Normal
    }

    EditorPress {
        id: area

        anchors.fill: parent
        says: root.followsWords ? qsTr("%1, word by word").arg(root.name) : root.name
        choice: true
        current: root.isCurrent
        clear: 0
        onClicked: root.clicked()
        onDoubleClicked: root.opened()
    }
}
