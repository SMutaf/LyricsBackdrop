import QtQuick

// A line of explanation under a control.
//
// Every setting in this window says what it does in words rather than
// leaving the user to find out by changing it and watching what happens.
Text {
    id: root

    EditorPalette { id: ui }

    wrapMode: Text.WordWrap
    color: ui.textDim
    font.pixelSize: ui.fontSize
}
