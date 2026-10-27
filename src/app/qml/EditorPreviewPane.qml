import QtQuick

// The preview: the real view, drawn at the size of the real screen and then
// scaled down as a whole.
//
// Scaling the whole thing rather than laying it out smaller is what makes the
// preview worth anything. Every number in the document is in pixels of the
// real screen, so a margin of seventy-two pixels has to look here like
// seventy-two pixels will look there, and it only does if the preview is the
// screen with a smaller lens on it.
Item {
    id: root

    EditorPalette { id: ui }

    readonly property int screenWidth: Math.max(1, preview.screenSize.width)
    readonly property int screenHeight: Math.max(1, preview.screenSize.height)

    readonly property real factor: Math.min((width - ui.pad * 2) / screenWidth,
                                            (height - ui.pad * 2 - caption.height - 10)
                                            / screenHeight)

    Rectangle {
        id: frame

        width: root.screenWidth * Math.max(0.01, root.factor)
        height: root.screenHeight * Math.max(0.01, root.factor)

        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(ui.pad, (parent.height - caption.height - 10 - height) / 2)

        color: "#000000"
        clip: true

        border.width: 1
        border.color: ui.line

        Loader {
            id: view

            width: root.screenWidth
            height: root.screenHeight

            transform: Scale {
                xScale: root.factor
                yScale: root.factor
            }

            // The view takes what it draws as a required property, so it has
            // to be supplied as the component is built rather than assigned
            // afterwards.
            Component.onCompleted: setSource("qrc:/lw/view/LyricsView.qml",
                                             {"lyrics": preview.lyrics})
        }
    }

    Text {
        id: caption

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: ui.pad

        text: qsTr("%1 · %2×%3 · the words are a placeholder song")
                  .arg(editor.styleName)
                  .arg(root.screenWidth)
                  .arg(root.screenHeight)
        color: ui.textDim
        font.pixelSize: ui.smallFontSize
    }
}
