import QtQuick
import QtQuick.Controls.Basic

// What the other button brings up on the preview: the thing pressed brought
// to the front of the others, or sent behind them.
//
// There are three things on the screen -- the words, the card they are on and
// the theme -- and the words are always on their card, so every order there
// is comes down to where the theme is: behind both, between them, or in
// front. See StyleEditor::setSceneStacking.
Popup {
    id: root

    objectName: "stackingMenu"

    // "words", "card" or "scene": what was pressed.
    property string thing: "words"

    // "back", "middle" or "front", and empty with no theme to be in front of
    // or behind.
    property string stacking: ""

    readonly property var choices: {
        const front = qsTr("Bring to front");
        const back = qsTr("Send to back");
        if (root.thing === "scene") {
            const all = [{ "label": front, "to": "front" }];
            if (editor.hasCard) {
                all.push({ "label": qsTr("Put between card and lyrics"), "to": "middle" });
            }
            all.push({ "label": back, "to": "back" });
            return all;
        }
        if (root.thing === "card") {
            // Sent back, a card goes behind the theme and leaves its words
            // where they can be read.
            return [{ "label": front, "to": "back" }, { "label": back, "to": "middle" }];
        }
        return [{ "label": front, "to": root.stacking === "middle" ? "middle" : "back" },
                { "label": back, "to": "front" }];
    }

    function openFor(thing, x, y) {
        root.thing = thing;
        root.x = Math.max(0, Math.min(x, root.parent.width - root.width));
        root.y = Math.max(0, Math.min(y, root.parent.height - root.height));
        root.open();
    }

    padding: 4
    width: 210

    EditorPalette { id: ui }

    background: Rectangle {
        color: ui.panel
        border.width: 1
        border.color: ui.line
        radius: ui.radius
    }

    contentItem: Column {
        Text {
            leftPadding: 10
            topPadding: 5
            bottomPadding: 5
            text: root.stacking === "" ? qsTr("Choose a theme to stack with")
                  : root.thing === "scene" ? qsTr("Theme")
                  : root.thing === "card" ? qsTr("Card") : qsTr("Lyrics")
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }

        Repeater {
            model: root.choices

            delegate: Rectangle {
                id: row

                required property var modelData

                objectName: "stacking:" + row.modelData.to

                width: root.availableWidth
                height: 28
                radius: ui.radius
                color: area.containsMouse ? ui.hover : "transparent"

                // Nothing to do where it is already so.
                enabled: root.stacking !== "" && root.stacking !== row.modelData.to
                opacity: row.enabled ? 1.0 : 0.4

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    text: row.modelData.label
                    color: ui.text
                    font.pixelSize: 12
                }

                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        root.close();
                        editor.setSceneStacking(row.modelData.to);
                    }
                }
            }
        }
    }
}
