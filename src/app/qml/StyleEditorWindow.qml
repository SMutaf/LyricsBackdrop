import QtQuick
import QtQuick.Window

// The style editor.
//
// Three columns: what to change on the left, what it looks like in the
// middle, and the controls for it on the right. The middle is the largest
// because it is the answer to every question the other two ask, and because
// nothing here is a number anybody can picture without seeing it.
//
// Nothing is applied on closing. Every change is on the desktop before the
// mouse is let go, which is why there is no save button to look for.
Item {
    id: root

    // Which panel is on the right: the themes, or the controls for one
    // category of properties.
    property bool themesOpen: false

    EditorPalette { id: ui }

    Rectangle {
        anchors.fill: parent
        color: ui.window
    }

    // --- The bar across the top ---------------------------------------------

    Item {
        id: header

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 56

        Text {
            anchors.left: parent.left
            anchors.leftMargin: ui.pad
            anchors.verticalCenter: parent.verticalCenter

            text: qsTr("How the lyrics look")
            color: ui.text
            font.pixelSize: ui.titleFontSize
            font.weight: Font.DemiBold
        }

        Row {
            anchors.right: parent.right
            anchors.rightMargin: ui.pad
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            EditorButton {
                label: qsTr("Undo")
                enabled: editor.canUndo
                onClicked: editor.undo()
            }

            EditorButton {
                label: qsTr("Redo")
                enabled: editor.canRedo
                onClicked: editor.redo()
            }

            EditorButton {
                label: qsTr("Reset everything")
                enabled: !editor.isDefault
                onClicked: editor.resetAll()
            }

            EditorButton {
                label: qsTr("Done")
                primary: true
                onClicked: Window.window.close()
            }
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: ui.line
        }
    }

    // --- The three columns --------------------------------------------------

    EditorCategoryList {
        id: categories

        anchors.left: parent.left
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: 180

        themesOpen: root.themesOpen

        onThemesRequested: root.themesOpen = true
        onCategoryRequested: function(id) {
            root.themesOpen = false;
            editor.category = id;
        }
    }

    Rectangle {
        anchors.left: categories.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: 1
        color: ui.line
    }

    // The themes are not a category of properties, so they are not a list
    // of controls either. A loader rather than two panels side by side: the
    // cards are live views, and the ones nobody is looking at should not
    // exist.
    Loader {
        id: panel

        anchors.right: parent.right
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: 320

        sourceComponent: root.themesOpen ? themePanel : propertyPanel
    }

    Component {
        id: propertyPanel

        EditorPropertyPanel {}
    }

    Component {
        id: themePanel

        EditorThemePanel {}
    }

    Rectangle {
        anchors.right: panel.left
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        width: 1
        color: ui.line
    }

    Rectangle {
        anchors.left: categories.right
        anchors.right: panel.left
        anchors.top: header.bottom
        anchors.bottom: parent.bottom
        anchors.leftMargin: 1
        anchors.rightMargin: 1

        color: ui.panel

        EditorPreviewPane {
            anchors.fill: parent
        }
    }

    // The two that are worth having on the keyboard. Everything else in this
    // window is something to be pointed at.
    Shortcut {
        sequences: [StandardKey.Undo]
        onActivated: editor.undo()
    }

    Shortcut {
        sequences: [StandardKey.Redo]
        onActivated: editor.redo()
    }
}
