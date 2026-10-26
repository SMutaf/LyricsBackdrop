import QtQuick
import com.github.smutaf.lyricswallpaper

// The wallpaper plugin: what the Plasma shell loads and draws as the desktop.
//
// On Windows the application owns a window and moves it onto the desktop. It
// cannot do that here, because the desktop belongs to the shell. So the view
// lives inside the shell instead, and reaches the application over a socket.
//
// Almost nothing is drawn here. The lyrics are the same file the window on
// Windows uses, loaded straight out of the plugin's own resources, which is
// what keeps the two from drifting apart. What this file adds is everything
// particular to being a wallpaper: the picture underneath, and saying
// something useful when the application is not running.
Item {
    id: root

    // Plasma reads this to decide how to lay the wallpaper out.
    property int fillMode: wallpaper.configuration.FillMode

    readonly property string preservedWallpaper: wallpaper.configuration.PreservedWallpaper

    LyricsStream {
        id: stream

        socketName: wallpaper.configuration.SocketName

        // The wallpaper the user had before switching to this plugin. The
        // plugin is the wallpaper now, so it has to draw the old one.
        wallpaperUrl: root.preservedWallpaper === ""
                      ? ""
                      : (root.preservedWallpaper.indexOf("file:") === 0
                         ? root.preservedWallpaper
                         : "file://" + root.preservedWallpaper)
    }

    // Behind everything, so a desktop with no picture is still the colour the
    // user chose rather than black.
    Rectangle {
        anchors.fill: parent
        color: wallpaper.configuration.Color
    }

    // The lyrics themselves, which are the shared view and nothing else. It
    // draws the preserved wallpaper as its own bottom layer, so the picture
    // and the words stay in step with each other.
    Loader {
        id: viewLoader

        anchors.fill: parent
        asynchronous: false

        Component.onCompleted: {
            // The view takes its data as a required property, so it has to be
            // supplied as the component is built rather than assigned after.
            setSource("qrc:/lw/view/LyricsView.qml", { "lyrics": stream.lyrics });
        }
    }

    // Said only while the application is not running. An empty desktop is
    // explained rather than merely empty, which is the difference between a
    // plugin that looks broken and one that looks ready.
    Text {
        anchors.centerIn: parent
        width: parent.width * 0.6

        visible: wallpaper.configuration.ShowWaitingMessage && !stream.connected
        opacity: 0.45

        text: i18n("Waiting for lyrics-wallpaper to start")
        color: "#ffffff"
        font.pixelSize: Math.max(14, Math.round(parent.height * 0.02))
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap

        Behavior on opacity {
            NumberAnimation { duration: 400 }
        }
    }
}
