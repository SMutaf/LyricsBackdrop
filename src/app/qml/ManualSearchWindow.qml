import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Searching for lyrics by hand, and choosing between versions.
//
// The list is the point. A song comes back several times over from different
// releases, and the only things that tell them apart are how long each runs
// and whether it is timed, so those are what the rows show.
Item {
    id: root

    readonly property int margin: 16
    readonly property int spacing: 10

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: root.margin
        spacing: root.spacing

        Label {
            Layout.fillWidth: true
            text: search.trackSummary
            font.bold: true
            elide: Text.ElideRight
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: root.spacing

            TextField {
                id: queryField

                Layout.fillWidth: true
                text: search.query
                placeholderText: qsTr("Artist and title")

                onTextChanged: search.query = text
                onAccepted: search.search()
            }

            Button {
                text: qsTr("Search")
                enabled: !search.searching
                onClicked: search.search()
            }
        }

        Label {
            Layout.fillWidth: true
            text: search.searching ? qsTr("Searching…") : search.message
            visible: text !== ""
            wrapMode: Text.WordWrap
            opacity: 0.75
        }

        ListView {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true

            clip: true
            model: search.results
            spacing: 4
            currentIndex: -1

            ScrollBar.vertical: ScrollBar {}

            delegate: ItemDelegate {
                id: row

                required property int index
                required property string title
                required property string artist
                required property string album
                required property string duration
                required property string durationDelta
                required property bool synced
                required property string preview

                width: list.width
                height: content.implicitHeight + root.spacing * 2

                highlighted: ListView.isCurrentItem
                onClicked: list.currentIndex = row.index
                onDoubleClicked: search.choose(row.index)

                ColumnLayout {
                    id: content

                    x: root.spacing
                    y: root.spacing
                    width: row.width - root.spacing * 2
                    spacing: 2

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: root.spacing

                        Label {
                            Layout.fillWidth: true
                            text: row.title
                            font.bold: true
                            elide: Text.ElideRight
                        }

                        // What tells one release from another, which is the
                        // whole reason this list exists.
                        Label {
                            text: row.duration
                            opacity: 0.8
                        }

                        Label {
                            text: row.synced ? qsTr("timed") : qsTr("not timed")
                            opacity: 0.7
                            font.pixelSize: 11
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        text: row.album === ""
                              ? row.artist
                              : qsTr("%1 — %2").arg(row.artist).arg(row.album)
                        elide: Text.ElideRight
                        opacity: 0.75
                    }

                    Label {
                        Layout.fillWidth: true
                        text: row.durationDelta
                        visible: text !== ""
                        font.pixelSize: 11
                        opacity: text === qsTr("matches this track") ? 0.9 : 0.6
                    }

                    // Enough of the words to recognise a version by, which is
                    // the other half of telling two of them apart.
                    Label {
                        Layout.fillWidth: true
                        text: row.preview
                        visible: row.ListView.isCurrentItem && text !== ""
                        wrapMode: Text.WordWrap
                        maximumLineCount: 4
                        elide: Text.ElideRight
                        opacity: 0.7
                        font.pixelSize: 11
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: root.spacing

            Label {
                Layout.fillWidth: true
                text: qsTr("What you choose is kept for this song, so it will be used every "
                           + "time it plays.")
                wrapMode: Text.WordWrap
                opacity: 0.7
                font.pixelSize: 11
            }

            Button {
                text: qsTr("Use this version")
                enabled: list.currentIndex >= 0
                onClicked: search.choose(list.currentIndex)
            }
        }
    }
}
