import QtQuick

// Keeps what Tab has reached in sight: scrolls the view it is given just far
// enough, as a page does.
Item {
    id: root

    required property Flickable view

    // How much of what is around it is kept in sight with it.
    property real room: 24

    readonly property Item reached: Window.activeFocusItem

    onReachedChanged: {
        let above = root.reached;
        while (above !== null && above !== root.view.contentItem) {
            above = above.parent;
        }
        if (above === null) {
            return;
        }

        const top = root.reached.mapToItem(root.view.contentItem, 0, 0).y;
        const bottom = top + root.reached.height;
        if (top - root.room < root.view.contentY) {
            root.view.contentY = Math.max(0, top - root.room);
        } else if (bottom + root.room > root.view.contentY + root.view.height) {
            const most = Math.max(0, root.view.contentHeight - root.view.height);
            root.view.contentY = Math.min(most, bottom + root.room - root.view.height);
        }
    }
}
