import QtQuick
import QtQuick.Controls.Basic

// The font, picked from the ones this machine has, each shown in itself.
//
// A box to type a family name into is no use: a name spelled slightly wrong
// silently falls back to something else, and nobody remembers what is
// installed. The list is filtered rather than scrolled through, because on
// most machines it is hundreds long.
Item {
    id: root

    property string value: ""

    signal picked(string family)

    implicitHeight: filter.height + 6 + list.height

    EditorPalette { id: ui }

    // An empty family means the system's own interface font, which is the
    // right default and has to be choosable again after moving off it.
    readonly property string systemLabel: qsTr("The system font")

    readonly property var families: {
        const all = Qt.fontFamilies();
        const wanted = query.text.trim().toLowerCase();

        const matching = [""];
        for (let index = 0; index < all.length; ++index) {
            if (wanted === "" || all[index].toLowerCase().indexOf(wanted) >= 0) {
                matching.push(all[index]);
            }
        }
        return matching;
    }

    Rectangle {
        id: filter

        width: parent.width
        height: 30
        radius: 6

        color: ui.panel
        border.width: 1
        border.color: query.activeFocus ? ui.accent : ui.line

        TextInput {
            id: query

            activeFocusOnTab: true
            Accessible.role: Accessible.EditableText
            Accessible.name: hint.text

            anchors.fill: parent
            anchors.leftMargin: 10
            anchors.rightMargin: 10
            verticalAlignment: TextInput.AlignVCenter

            color: ui.text
            font.pixelSize: ui.fontSize
            selectByMouse: true
            selectionColor: ui.accentDim
        }

        Text {
            id: hint

            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.verticalCenter: parent.verticalCenter

            visible: query.text === ""
            text: qsTr("Search the fonts on this machine")
            color: ui.textDim
            font.pixelSize: ui.fontSize
        }
    }

    Rectangle {
        id: list

        width: parent.width
        height: 170
        y: filter.height + 6
        radius: 6

        color: ui.panel
        border.width: view.activeFocus ? 2 : 1
        border.color: view.activeFocus ? ui.text : ui.line

        ListView {
            id: view

            // One stop for Tab rather than hundreds: the arrows go from font
            // to font.
            function step(by) {
                const at = Math.max(0, root.families.indexOf(root.value));
                const next = Math.max(0, Math.min(root.families.length - 1, at + by));
                root.picked(root.families[next]);
                view.positionViewAtIndex(next, ListView.Contain);
            }

            activeFocusOnTab: true
            Accessible.role: Accessible.List
            Accessible.name: root.value === "" ? root.systemLabel : root.value
            Keys.onUpPressed: view.step(-1)
            Keys.onDownPressed: view.step(1)

            anchors.fill: parent
            anchors.margins: 1
            clip: true
            model: root.families
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: EditorScrollBar {}

            delegate: Item {
                id: entry

                required property string modelData

                readonly property bool current: entry.modelData === root.value

                width: view.width
                height: 30

                Rectangle {
                    anchors.fill: parent
                    color: {
                        if (entry.current) {
                            return ui.accentDim;
                        }
                        return area.containsMouse ? ui.hover : "transparent";
                    }
                }

                Text {
                    anchors.left: parent.left
                    anchors.leftMargin: 10
                    anchors.right: parent.right
                    anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter

                    // Shown in itself, which is the only way to choose one.
                    text: entry.modelData === "" ? root.systemLabel : entry.modelData
                    font.family: entry.modelData === ""
                                 ? Qt.application.font.family
                                 : entry.modelData
                    font.pixelSize: ui.fontSize
                    color: entry.current ? ui.text : ui.textDim
                    elide: Text.ElideRight
                }

                MouseArea {
                    id: area

                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.picked(entry.modelData)
                }
            }
        }
    }
}
