import QtQuick

// One key across the top of the mixer, picking which group of controls is
// on it: Text, Colours, Animation and so on.
Item {
    id: root

    objectName: "categoryRow"

    property string label: ""
    property bool current: false

    signal clicked()

    implicitWidth: name.implicitWidth + 32
    implicitHeight: 28

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        radius: 4

        border.width: 1
        border.color: root.current ? Qt.darker(ui.accent, 1.6) : "#0b0e12"

        gradient: Gradient {
            GradientStop { position: 0.0; color: root.current ? "#4a3d1c" : (area.containsMouse ? "#323c4c" : "#2a3340") }
            GradientStop { position: 1.0; color: root.current ? "#2f2714" : "#1b212b" }
        }
    }

    EditorLed {
        anchors.left: parent.left
        anchors.leftMargin: 8
        anchors.verticalCenter: parent.verticalCenter
        width: 6
        height: 6
        on: root.current
        colour: ui.accent
    }

    Text {
        id: name

        anchors.left: parent.left
        anchors.leftMargin: 20
        anchors.verticalCenter: parent.verticalCenter

        text: root.label
        color: root.current ? ui.accent : ui.textDim
        font.pixelSize: 11
        font.capitalization: Font.AllUppercase
        font.letterSpacing: 1
        font.weight: Font.DemiBold
    }

    MouseArea {
        id: area

        anchors.fill: parent
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor
        onClicked: root.clicked()
    }
}
