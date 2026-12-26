import QtQuick
import QtQuick.Controls.Basic

// What the other button brings up on the preview: the thing pressed brought
// to the front of the others or sent behind them, or taken away.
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

    // The thing pressed is not wanted any more.
    signal deleted(string thing)

    // Nothing to stack without a theme.
    readonly property var choices: {
        if (root.stacking === "") {
            return [];
        }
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

    function deleteIt() {
        root.close();
        root.deleted(root.thing);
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

    component Choice: Rectangle {
        id: line

        property string says
        // The key that does the same.
        property string key

        signal clicked()

        width: root.availableWidth
        height: 28
        radius: ui.radius
        color: area.containsMouse ? ui.hover : "transparent"
        opacity: line.enabled ? 1.0 : 0.4

        Text {
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: line.says
            color: ui.text
            font.pixelSize: 12
        }

        Text {
            anchors.right: parent.right
            anchors.rightMargin: 10
            anchors.verticalCenter: parent.verticalCenter
            text: line.key
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }

        MouseArea {
            id: area

            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: line.clicked()
        }
    }

    contentItem: Column {
        Text {
            leftPadding: 10
            topPadding: 5
            bottomPadding: 5
            text: root.thing === "scene" ? qsTr("Theme")
                  : root.thing === "card" ? qsTr("Card") : qsTr("Lyrics")
            color: ui.textDim
            font.pixelSize: ui.smallFontSize
        }

        Repeater {
            model: root.choices

            delegate: Choice {
                id: row

                required property var modelData

                objectName: "stacking:" + row.modelData.to

                // Nothing to do where it is already so.
                enabled: root.stacking !== row.modelData.to
                says: row.modelData.label
                onClicked: {
                    root.close();
                    editor.setSceneStacking(row.modelData.to);
                }
            }
        }

        Item {
            width: root.availableWidth
            height: 9
            visible: root.choices.length > 0

            Rectangle {
                width: parent.width
                height: 1
                anchors.verticalCenter: parent.verticalCenter
                color: ui.line
            }
        }

        // The words in a card are the card's: it is what goes, as with the key.
        Choice {
            objectName: "deleteThing"

            says: root.thing === "scene" ? qsTr("Delete theme")
                  : root.thing === "card" || editor.hasCard ? qsTr("Delete card") : qsTr("Delete lyrics")
            key: qsTr("Del")
            onClicked: root.deleteIt()

            // The window's own keys are off while this is up.
            Shortcut {
                enabled: root.opened
                sequences: [StandardKey.Delete]
                onActivated: root.deleteIt()
            }
        }
    }
}
