import QtQuick

// The desktop's own icons, where they really are.
//
// Drawn at the size of the real screen and scaled down with everything else
// in the preview, so an icon lands exactly where it lands on the desktop.
// Faded, because they are here to be placed around rather than looked at,
// and the words are what is being judged.
Item {
    id: root

    opacity: 0.55

    Repeater {
        model: desktopIcons

        delegate: Item {
            id: icon

            required property string name
            required property int cellX
            required property int cellY
            required property int cellWidth
            required property int cellHeight
            required property string image

            x: icon.cellX
            y: icon.cellY
            width: icon.cellWidth
            height: icon.cellHeight

            readonly property int pictureSize: Math.min(48, Math.round(icon.cellWidth * 0.62))

            Image {
                id: picture

                anchors.horizontalCenter: parent.horizontalCenter
                y: Math.round(icon.cellHeight * 0.08)

                width: icon.pictureSize
                height: icon.pictureSize

                source: icon.image
                visible: icon.image !== ""
                smooth: true
            }

            // The name under it, as the desktop draws it: two lines at most,
            // light on a dark edge so it can be read over any wallpaper.
            Text {
                anchors.top: picture.bottom
                anchors.topMargin: 4
                anchors.left: parent.left
                anchors.right: parent.right

                text: icon.name
                color: "#ffffff"
                style: Text.Outline
                styleColor: "#80000000"

                font.pixelSize: Math.max(9, Math.round(icon.pictureSize * 0.26))
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }
    }
}
