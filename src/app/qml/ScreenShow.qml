import QtQuick
import QtQuick.Window

import "../view/screens/screens.js" as Screens

// What fills the full-screen window: the screen chosen, the keys that work in it,
// and a line at the foot that says which they are when the mouse is moved.
Item {
    id: root

    required property var lyrics

    // Whether to say how to close it as it opens.
    property bool greeting: false

    signal closeRequested()

    readonly property bool seen: Window.window !== null && Window.window.visible
                                 && Window.visibility !== Window.Minimized

    focus: true

    function turn(by) {
        const count = Screens.all.length;
        settings.screenLook = Screens.all[(Screens.indexOf(settings.screenLook) + by + count) % count].id;
        line.show();
    }

    Keys.onPressed: function(event) {
        if (event.key === Qt.Key_Escape) {
            root.closeRequested();
        } else if (event.key === Qt.Key_Right) {
            root.turn(1);
        } else if (event.key === Qt.Key_Left) {
            root.turn(-1);
        } else {
            return;
        }
        event.accepted = true;
    }

    Loader {
        id: view

        objectName: "fullScreen"
        anchors.fill: parent

        Component.onCompleted: setSource("qrc:/lw/view/ScreenView.qml",
                                         {"lyrics": root.lyrics, "look": settings.screenLook,
                                          "options": settings.screenOptions,
                                          "sharpness": Screen.devicePixelRatio,
                                          "offsetMs": settings.manualOffsetMs})
        onLoaded: {
            item.look = Qt.binding(() => settings.screenLook);
            item.options = Qt.binding(() => settings.screenOptions);
            item.offsetMs = Qt.binding(() => settings.manualOffsetMs);
            item.sharpness = Qt.binding(() => Screen.devicePixelRatio);
            item.running = Qt.binding(() => root.seen);
        }
    }

    MouseArea {
        id: mouse

        property real fromX: -1
        property real fromY: -1

        anchors.fill: parent
        hoverEnabled: true
        // Out of the way once it has been still for a while.
        cursorShape: line.up ? Qt.ArrowCursor : Qt.BlankCursor

        // Really moved, and not only found where it is as the window opens.
        onPositionChanged: function(event) {
            if (mouse.fromX < 0) {
                mouse.fromX = event.x;
                mouse.fromY = event.y;
            } else if (Math.abs(event.x - mouse.fromX) + Math.abs(event.y - mouse.fromY) > 12) {
                mouse.fromX = event.x;
                mouse.fromY = event.y;
                line.show();
            }
        }
        onDoubleClicked: root.closeRequested()
    }

    Rectangle {
        id: line

        objectName: "screenKeys"

        property bool up: false

        function show() {
            line.up = true;
            away.restart();
        }

        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - height - 36
        width: words.width + 44
        height: 44
        radius: 22
        color: "#d9101010"
        opacity: line.up ? 1 : 0
        visible: opacity > 0

        Behavior on opacity { NumberAnimation { duration: 220; easing.type: Easing.OutCubic } }

        Row {
            id: words

            anchors.centerIn: parent
            spacing: 22

            Text {
                text: Screens.all[Screens.indexOf(settings.screenLook)].name
                color: "#ffffff"
                font.pixelSize: 15
                font.weight: Font.DemiBold
            }
            Text {
                text: qsTr("Arrow keys for another screen")
                color: "#b8b8b8"
                font.pixelSize: 15
            }
            Text {
                text: qsTr("Esc to close")
                color: "#b8b8b8"
                font.pixelSize: 15
            }
        }

        Timer {
            id: away

            interval: 2600
            onTriggered: line.up = false
        }
    }

    Component.onCompleted: {
        if (root.greeting) {
            line.show();
        }
    }
}
