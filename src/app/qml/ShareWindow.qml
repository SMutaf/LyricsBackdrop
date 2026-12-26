import QtQuick

// The window a picture is made in to be shared.
//
// The picture itself, as it will be sent, takes most of it. Under it the line
// it has, which is the one choice made every time; beside it its shape, which
// is mostly the same as the last time; and at the foot of that what it was
// all for, copying it and saving it.
Item {
    id: root

    signal closeRequested()

    EditorPalette { id: ui }

    readonly property bool ready: shared.turn > 0
    readonly property bool idle: root.ready && !shared.drawing

    focus: true

    Keys.onPressed: function(event) {
        if (event.key === Qt.Key_Escape) {
            root.closeRequested();
        } else if (event.key === Qt.Key_Left) {
            shared.stepLine(-1);
        } else if (event.key === Qt.Key_Right) {
            shared.stepLine(1);
        } else if (event.matches(StandardKey.Copy)) {
            shared.copy();
        } else if (event.matches(StandardKey.Save)) {
            shared.save();
        } else {
            return;
        }
        event.accepted = true;
    }

    Rectangle {
        anchors.fill: parent
        color: ui.stage
    }

    // --- the picture ----------------------------------------------------------

    Item {
        id: stage

        anchors.left: parent.left
        anchors.right: side.left
        anchors.top: parent.top
        anchors.bottom: lineRow.top
        anchors.margins: 24
        anchors.bottomMargin: 10

        readonly property real fit: Math.min(width / Math.max(1, shared.pixels.width),
                                             height / Math.max(1, shared.pixels.height))

        // The same soft shadow the preview in the settings stands on.
        Repeater {
            model: 14

            delegate: Rectangle {
                required property int index

                readonly property real spread: 1 + index * 1.5

                x: picture.x - spread
                y: picture.y - spread + 5
                width: picture.width + spread * 2
                height: picture.height + spread * 2
                radius: spread + 2
                color: "#000000"
                opacity: ui.dark ? 0.03 : 0.012
                visible: shared.hasSong && !shared.broken
            }
        }

        Rectangle {
            id: picture

            objectName: "sharedPicture"

            anchors.centerIn: parent
            width: Math.round(shared.pixels.width * stage.fit)
            height: Math.round(shared.pixels.height * stage.fit)
            visible: shared.hasSong && !shared.broken
            color: ui.field

            // The one before stays until the next is there. Shrunk through
            // smaller copies of itself: it is several times this size.
            Image {
                anchors.fill: parent
                visible: root.ready
                source: root.ready ? "image://shared/" + shared.turn : ""
                cache: false
                mipmap: true
                smooth: true
            }

            Text {
                anchors.centerIn: parent
                visible: !root.ready
                text: qsTr("Drawing…")
                color: ui.textDim
                font.pixelSize: ui.fontSize
            }
        }

        Text {
            objectName: "sharedNothing"

            anchors.centerIn: parent
            width: Math.min(360, parent.width)
            visible: !picture.visible
            text: shared.broken ? qsTr("The picture could not be drawn on this computer.")
                                : qsTr("Play a song, and a picture of it is made here.")
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            color: ui.textDim
            font.pixelSize: 15
        }
    }

    // --- the line in it ---------------------------------------------------------

    Item {
        id: lineRow

        anchors.left: parent.left
        anchors.right: side.left
        anchors.bottom: parent.bottom
        anchors.leftMargin: 24
        anchors.rightMargin: 24
        anchors.bottomMargin: 14
        height: 58

        // To be read at a glance from the picture above it, and not only looked up.
        Row {
            anchors.centerIn: parent
            spacing: 18
            visible: shared.hasSong && shared.hasLines

            EditorButton {
                objectName: "lineBefore"
                anchors.verticalCenter: parent.verticalCenter
                width: 44
                height: 44
                textSize: 24
                label: "‹"
                enabled: shared.canGoBack
                onClicked: shared.stepLine(-1)
            }

            Text {
                objectName: "sharedLine"
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, lineRow.width - 130)
                text: shared.line
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
                color: ui.text
                font.pixelSize: 21
                font.weight: Font.DemiBold
            }

            EditorButton {
                objectName: "lineAfter"
                anchors.verticalCenter: parent.verticalCenter
                width: 44
                height: 44
                textSize: 24
                label: "›"
                enabled: shared.canGoOn
                onClicked: shared.stepLine(1)
            }
        }

        Text {
            anchors.centerIn: parent
            visible: shared.hasSong && !shared.hasLines && shared.subject !== "theme"
            text: qsTr("This song has no lyrics to choose from")
            color: ui.textDim
            font.pixelSize: 16
        }
    }

    // --- its shape, and what to do with it ----------------------------------------

    Rectangle {
        id: side

        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 268
        color: ui.panel

        Rectangle {
            width: 1
            height: parent.height
            color: ui.line
        }

        Column {
            id: choices

            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: ui.pad
            spacing: 8
            enabled: shared.hasSong
            opacity: enabled ? 1 : 0.45

            SettingsHeading {
                width: parent.width
                title: qsTr("Shape")
            }

            Repeater {
                model: [{ "id": "square", "name": qsTr("Square"), "use": qsTr("A post") },
                        { "id": "story", "name": qsTr("Upright"), "use": qsTr("A story on a phone") },
                        { "id": "wide", "name": qsTr("Wide"), "use": qsTr("Reddit, Discord, a computer") }]

                delegate: ShareShape {
                    required property var modelData

                    objectName: "shape_" + modelData.id
                    width: choices.width
                    shape: modelData.id
                    name: modelData.name
                    use: modelData.use
                    current: shared.shape === modelData.id
                    onChosen: shared.shape = modelData.id
                }
            }

            SettingsHeading {
                width: parent.width
                visible: shared.subject === "card"
                title: qsTr("Behind the card")
            }

            EditorChoice {
                readonly property var labels: [qsTr("Album colours"), qsTr("My wallpaper")]

                objectName: "sharedBackdrop"
                width: parent.width
                visible: shared.subject === "card"
                says: qsTr("Behind the card")
                options: labels
                value: labels[shared.backdrop === "wallpaper" ? 1 : 0]
                onChosen: function(label) { shared.backdrop = label === labels[1] ? "wallpaper" : "album"; }
            }

            SettingsNote {
                objectName: "softCover"
                width: parent.width
                topPadding: 4
                visible: shared.subject === "card" && shared.softCover
                font.pixelSize: ui.smallFontSize
                text: qsTr("The player gave a small cover for this song, so it is a little soft in a "
                           + "picture this large. A card that shows it small hides that best.")
            }
        }

        Column {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: ui.pad
            spacing: 8

            // What became of it, where the buttons are looked at.
            SettingsNote {
                objectName: "sharedDone"
                width: parent.width
                visible: text !== ""
                color: shared.done === "unsaved" ? ui.ledRed : ui.text
                text: shared.done === "copied" ? qsTr("Copied. Paste it where you want to share it.")
                    : shared.done === "saving" ? qsTr("Saving…")
                    : shared.done === "saved" ? qsTr("Saved in your pictures.")
                    : shared.done === "unsaved" ? qsTr("The picture could not be saved. Is there room on the disk?")
                    : ""
            }

            EditorButton {
                objectName: "openSaved"
                visible: shared.done === "saved"
                width: parent.width
                label: qsTr("Open the folder")
                onClicked: shared.showSaved()
            }

            EditorButton {
                objectName: "copyPicture"
                width: parent.width
                height: 36
                primary: true
                enabled: root.idle
                label: qsTr("Copy picture")
                onClicked: shared.copy()
            }

            EditorButton {
                objectName: "savePicture"
                width: parent.width
                height: 36
                enabled: root.idle && shared.done !== "saving"
                label: qsTr("Save picture")
                onClicked: shared.save()
            }

            Text {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                visible: shared.hasSong
                text: shared.pixels.width + " × " + shared.pixels.height
                color: ui.textDim
                font.pixelSize: ui.smallFontSize
            }
        }
    }
}
