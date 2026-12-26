import QtQuick

// A lyric style, as a card. The themes' card, under its own name: the two are
// the same thing, a live view of what choosing it would do.
//
// A style that can follow each word as it is sung is marked for it, in the
// corner the other tags leave free.
EditorThemeCard {
    id: root

    objectName: "lyricStyleCard"

    property bool followsWords: false

    says: root.followsWords ? qsTr("%1, word by word").arg(root.name) : root.name

    marks: EditorWordMark {
        x: 7
        y: 7
        visible: root.followsWords
        open: root.hovered
    }
}
