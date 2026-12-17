import QtQuick

// Light, dark, or whatever the desktop is set to: the switch every site has
// in its corner, and here for the same reason.
Rectangle {
    id: root

    EditorPalette { id: ui }

    implicitWidth: row.implicitWidth + 6
    implicitHeight: 30

    radius: height / 2
    color: "transparent"
    border.width: 1
    border.color: ui.line

    Row {
        id: row

        anchors.centerIn: parent
        spacing: 2

        Repeater {
            model: [
                { "id": "light", "label": "", "tip": qsTr("Light") },
                { "id": "dark", "label": "", "tip": qsTr("Dark") },
                { "id": "system", "label": qsTr("System"), "tip": qsTr("Follow the desktop") }
            ]

            delegate: Rectangle {
                id: key

                required property var modelData

                readonly property bool current: ui.mode === key.modelData.id

                width: key.modelData.label === "" ? 30 : name.implicitWidth + 18
                height: 24
                radius: height / 2

                color: key.current ? ui.accent : (area.containsMouse ? ui.hover : "transparent")

                // The sun and the moon, drawn rather than taken from a font
                // that may not have them.
                Canvas {
                    id: icon

                    anchors.centerIn: parent
                    width: 14
                    height: 14
                    visible: key.modelData.label === ""

                    readonly property color ink: key.current ? ui.onAccent : ui.textDim
                    onInkChanged: requestPaint()

                    onPaint: {
                        const ctx = getContext("2d");
                        ctx.reset();
                        ctx.strokeStyle = icon.ink;
                        ctx.fillStyle = icon.ink;
                        ctx.lineWidth = 1.4;
                        ctx.lineCap = "round";

                        if (key.modelData.id === "light") {
                            ctx.beginPath();
                            ctx.arc(7, 7, 2.8, 0, Math.PI * 2);
                            ctx.stroke();
                            for (let r = 0; r < 8; ++r) {
                                const a = r * Math.PI / 4;
                                ctx.beginPath();
                                ctx.moveTo(7 + Math.cos(a) * 4.8, 7 + Math.sin(a) * 4.8);
                                ctx.lineTo(7 + Math.cos(a) * 6.3, 7 + Math.sin(a) * 6.3);
                                ctx.stroke();
                            }
                        } else {
                            // A crescent: a disc with a disc taken out of it.
                            ctx.beginPath();
                            ctx.arc(7, 7, 5.5, 0, Math.PI * 2);
                            ctx.fill();
                            ctx.globalCompositeOperation = "destination-out";
                            ctx.beginPath();
                            ctx.arc(9.8, 4.6, 4.6, 0, Math.PI * 2);
                            ctx.fill();
                            ctx.globalCompositeOperation = "source-over";
                        }
                    }
                }

                Text {
                    id: name

                    anchors.centerIn: parent
                    visible: key.modelData.label !== ""

                    text: key.modelData.label
                    color: key.current ? ui.onAccent : ui.textDim
                    font.family: ui.monoFont
                    font.pixelSize: 10
                    font.capitalization: Font.AllUppercase
                    font.letterSpacing: ui.labelSpacing
                }

                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: settings.editorMode = key.modelData.id
                }
            }
        }
    }
}
