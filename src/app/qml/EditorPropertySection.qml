import QtQuick

// One category of the controls, as a section that opens and shuts.
//
// Shut, it still says what is in it and how much of it has been changed, so
// nothing is hidden by being put away. Open, it is the rows the schema gives
// that category, the same rows the tabs used to show one at a time.
Item {
    id: root

    property string group: ""
    property string title: ""
    property bool open: true

    signal toggled()

    readonly property var rows: group === "" ? null : editor.propertiesFor(group)

    implicitHeight: header.height + (root.open ? body.height + 10 : summary.height + 14)

    EditorPalette { id: ui }

    Rectangle {
        width: parent.width
        height: 1
        color: ui.line
    }

    Item {
        id: header

        width: parent.width
        height: 44

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: root.toggled()
        }

        // A chevron: pointing down while open, right while shut.
        Item {
            id: chevron

            x: ui.pad
            anchors.verticalCenter: parent.verticalCenter
            width: 10
            height: 10
            rotation: root.open ? 0 : -90

            Behavior on rotation {
                NumberAnimation { duration: 120 }
            }

            Canvas {
                anchors.fill: parent

                readonly property color ink: ui.textDim
                onInkChanged: requestPaint()

                onPaint: {
                    const ctx = getContext("2d");
                    ctx.reset();
                    ctx.strokeStyle = ink;
                    ctx.lineWidth = 1.5;
                    ctx.lineCap = "round";
                    ctx.lineJoin = "round";
                    ctx.beginPath();
                    ctx.moveTo(1.5, 3);
                    ctx.lineTo(5, 6.5);
                    ctx.lineTo(8.5, 3);
                    ctx.stroke();
                }
            }
        }

        Text {
            anchors.left: chevron.right
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            text: root.title
            color: ui.text
            font.pixelSize: ui.fontSize
            font.weight: Font.DemiBold
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: ui.pad
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10
            visible: root.rows !== null && root.rows.changedCount > 0

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: changed.implicitWidth + 12
                height: 18
                radius: 9
                color: ui.selected

                Text {
                    id: changed

                    anchors.centerIn: parent
                    text: root.rows === null ? "" : qsTr("%n changed", "", root.rows.changedCount)
                    color: ui.text
                    font.family: ui.monoFont
                    font.pixelSize: 10
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Reset")
                color: resetArea.containsMouse ? ui.text : ui.textDim
                font.pixelSize: ui.smallFontSize
                font.underline: true

                MouseArea {
                    id: resetArea

                    anchors.fill: parent
                    anchors.margins: -6
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: editor.resetGroup(root.group)
                }
            }
        }
    }

    // Shut: the names of what is inside.
    Text {
        id: summary

        anchors.top: header.bottom
        anchors.topMargin: -8
        x: ui.pad + 20
        width: parent.width - x - ui.pad
        visible: !root.open

        text: root.rows === null ? "" : root.rows.summary
        color: ui.textDim
        font.pixelSize: ui.smallFontSize
        wrapMode: Text.WordWrap
        maximumLineCount: 2
        elide: Text.ElideRight
    }

    // Open: the rows. Made only while open, so a shut section costs nothing.
    Column {
        id: body

        anchors.top: header.bottom
        x: ui.pad
        width: parent.width - ui.pad * 2
        visible: root.open

        Repeater {
            model: root.open ? root.rows : null

            delegate: EditorPropertyRow {
                width: body.width
            }
        }
    }
}
