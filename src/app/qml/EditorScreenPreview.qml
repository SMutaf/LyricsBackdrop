import QtQuick

import "screen_sample.js" as Sample

// The screen chosen, as the whole display will show it, with a lens on it that
// makes it smaller.
Item {
    id: root

    property bool live: true

    readonly property int screenWidth: Math.max(1, preview.screenSize.width)
    readonly property int screenHeight: Math.max(1, preview.screenSize.height)
    readonly property real factor: Math.max(0.01, Math.min((width - ui.pad * 2) / screenWidth,
                                                           (height - ui.pad * 2) / screenHeight))

    EditorPalette { id: ui }

    Rectangle {
        anchors.centerIn: parent
        width: Math.round(root.screenWidth * root.factor)
        height: Math.round(root.screenHeight * root.factor)
        color: "#000000"
        clip: true

        Loader {
            id: view

            objectName: "screenPreview"
            anchors.fill: parent

            Component.onCompleted: setSource("qrc:/lw/view/ScreenView.qml",
                                             {"lyrics": preview.lyrics, "look": settings.screenLook,
                                              "options": settings.screenOptions,
                                              "sampleArt": Sample.art, "samplePalette": Sample.palette})
            onLoaded: {
                item.look = Qt.binding(() => settings.screenLook);
                item.options = Qt.binding(() => settings.screenOptions);
                item.running = Qt.binding(() => root.live);
            }
        }
    }
}
