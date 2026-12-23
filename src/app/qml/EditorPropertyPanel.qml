import QtQuick
import QtQuick.Controls.Basic

// The controls for whatever is open on the wallpaper, as one column.
//
// Every category the look has is a section in it, one under the other, so
// nothing is out of sight behind a tab nobody opens. The first two are open
// to begin with, which is where most people stop; the rest are shut but say
// what is in them, and Advanced is shut until somebody wants it. Nothing here
// knows the name of a single property.
Item {
    id: root

    objectName: "propertyPanel"

    // The categories to show, in order, as [{id, label}].
    property var groups: []

    // What is said when there is nothing to show.
    property string emptyText: qsTr("Nothing to change here")

    // The section at the top of the view, for the row of names above to
    // light up as the column is scrolled.
    readonly property string topGroup: {
        const y = flick.contentY + 8;
        let found = root.groups.length > 0 ? root.groups[0].id : "";
        for (let index = 0; index < sections.count; ++index) {
            const section = sections.itemAt(index);
            if (section !== null && section.y <= y) {
                found = section.group;
            }
        }
        return found;
    }

    EditorPalette { id: ui }

    // Which sections the user has opened or shut, by category, kept while
    // the window is open so going from the words to a theme and back does
    // not undo it.
    property var opened: ({})

    function isOpen(group, index) {
        if (root.opened[group] !== undefined) {
            return root.opened[group];
        }
        return group !== "advanced" && index < 2;
    }

    function setOpen(group, open) {
        const next = Object.assign({}, root.opened);
        next[group] = open;
        root.opened = next;
    }

    // Brings a section into view, opening it if it was shut: what picking
    // its name above does.
    function reveal(group) {
        for (let index = 0; index < sections.count; ++index) {
            const section = sections.itemAt(index);
            if (section !== null && section.group === group) {
                root.setOpen(group, true);
                flick.contentY = Math.max(0, Math.min(section.y, flick.contentHeight - flick.height));
                return;
            }
        }
    }

    function titleOf(group) {
        if (group.id === "lyricStyle") {
            return qsTr("Basics");
        }
        if (group.id === "cards") {
            return qsTr("Card");
        }
        return group.label;
    }

    EditorFocusFollow { view: flick }

    Flickable {
        id: flick

        anchors.fill: parent
        anchors.bottomMargin: ui.pad

        contentWidth: width
        contentHeight: column.height + ui.pad
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: EditorScrollBar {}

        Behavior on contentY {
            NumberAnimation { duration: 180; easing.type: Easing.OutCubic }
        }

        Column {
            id: column

            width: flick.width

            Repeater {
                id: sections

                model: root.groups

                delegate: EditorPropertySection {
                    required property var modelData
                    required property int index

                    width: column.width
                    group: modelData.id
                    title: root.titleOf(modelData)
                    open: root.isOpen(modelData.id, index)
                    onToggled: root.setOpen(modelData.id, !open)
                }
            }
        }
    }

    // Nothing to say rather than an empty panel.
    Text {
        anchors.centerIn: parent
        visible: root.groups.length === 0
        text: root.emptyText
        color: ui.textDim
        font.pixelSize: ui.fontSize
    }
}
