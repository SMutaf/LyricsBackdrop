import QtQuick
import QtQuick.Controls.Basic

// Everything that is not about the look.
//
// One page per section, drawn with the same controls as the rest of the
// window. Nothing here has a save button: every control writes its setting
// as it is used and the application follows at once, so what is on screen is
// always what is in effect.
Item {
    id: root

    objectName: "settingsPane"

    property string section: ""

    function componentFor(id) {
        switch (id) {
        case "sync": return syncPage;
        case "players": return playersPage;
        case "alerts": return alertsPage;
        case "screen": return screenPage;
        case "general": return generalPage;
        case "about": return aboutPage;
        }
        return null;
    }

    EditorPalette { id: ui }

    EditorFocusFollow { view: flick }

    Flickable {
        id: flick

        anchors.fill: parent

        contentWidth: width
        contentHeight: page.height + ui.pad * 3
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: EditorScrollBar {}

        Loader {
            id: page

            // A column of text is no easier to read for being as wide as the
            // window, so it stops and sits in the middle.
            width: Math.min(620, Math.max(240, flick.width - ui.pad * 4))
            x: Math.max(ui.pad * 2, (flick.width - width) / 2)
            y: ui.pad

            sourceComponent: root.componentFor(root.section)
        }
    }

    // --- Sync ---------------------------------------------------------------

    Component {
        id: syncPage

        Column {
            spacing: 14

            SettingsHeading {
                width: parent.width
                title: qsTr("Sync")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("If the words arrive before or after the singing, shift them.")
            }

            Item {
                width: parent.width
                height: 26

                Text {
                    id: earlier

                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter

                    text: qsTr("Earlier")
                    color: ui.textDim
                    font.pixelSize: ui.smallFontSize
                }

                Text {
                    id: later

                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    text: qsTr("Later")
                    color: ui.textDim
                    font.pixelSize: ui.smallFontSize
                }

                EditorSlider {
                    anchors.left: earlier.right
                    anchors.right: later.left
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter

                    says: qsTr("Sync")
                    from: -3000
                    to: 3000
                    stepSize: 50
                    value: settings.manualOffsetMs

                    onMoved: function(amount) { settings.manualOffsetMs = Math.round(amount); }
                }
            }

            Item {
                width: parent.width
                height: 32

                Text {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter

                    text: settings.manualOffsetMs === 0
                          ? qsTr("No shift")
                          : (settings.manualOffsetMs > 0
                             ? qsTr("%1 ms later").arg(settings.manualOffsetMs)
                             : qsTr("%1 ms earlier").arg(-settings.manualOffsetMs))
                    color: ui.text
                    font.pixelSize: ui.fontSize
                }

                EditorButton {
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

                    label: qsTr("Reset")
                    enabled: settings.manualOffsetMs !== 0
                    onClicked: settings.manualOffsetMs = 0
                }
            }

            SettingsSwitch {
                objectName: "wordByWordSwitch"
                width: parent.width

                label: qsTr("Word by word")
                note: qsTr("Songs that say when each word is sung are shown word by word in the lyric "
                           + "styles and on the full-screen screens marked for it. The others, and "
                           + "every song with this off, are shown line by line.")
                checked: settings.wordByWord
                onToggled: function(state) { settings.wordByWord = state; }
            }
        }
    }

    // --- Players ------------------------------------------------------------

    Component {
        id: playersPage

        Column {
            spacing: 14

            SettingsHeading {
                width: parent.width
                title: qsTr("Players")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("The song is only taken from the players turned on here. When several "
                           + "of them play at once, it is usually the last one that started.")
            }

            SettingsNote {
                width: parent.width
                visible: machine.playerIds.length === 0
                text: qsTr("No player is open. Play something, and what it plays in shows up here.")
            }

            Repeater {
                model: machine.playerIds

                delegate: SettingsSwitch {
                    id: player

                    required property string modelData

                    readonly property var about: machine.players[player.modelData] || {}

                    objectName: "playerSwitch"
                    width: parent.width

                    label: player.about.name || player.modelData
                    note: player.about.followed ? qsTr("The song is taken from here now")
                          : player.about.playing ? qsTr("Playing")
                          : player.about.paused ? qsTr("Paused")
                          : player.about.open ? qsTr("Open")
                          : qsTr("Not open")
                    checked: settings.ignoredPlayers[player.modelData] === undefined
                    onToggled: function(state) {
                        settings.setPlayerIgnored(player.modelData, player.label, !state);
                    }
                }
            }

            SettingsNote {
                width: parent.width
                text: qsTr("A browser counts as one player, whichever site is playing in it.")
                font.pixelSize: ui.smallFontSize
            }
        }
    }

    // --- Notifications ------------------------------------------------------

    Component {
        id: alertsPage

        Column {
            spacing: 14

            SettingsHeading {
                width: parent.width
                title: qsTr("Notifications")
            }

            SettingsSwitch {
                width: parent.width

                label: qsTr("Tell me when a song has no lyrics")
                note: qsTr("Only for music, and only once per song.")
                checked: settings.notificationsEnabled
                onToggled: function(state) { settings.notificationsEnabled = state; }
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Artists you have muted")
            }

            SettingsNote {
                width: parent.width
                visible: settings.mutedArtists.length === 0
                text: qsTr("Nobody is muted. A muted artist is never the subject of one of "
                           + "these notices again.")
            }

            Repeater {
                model: settings.mutedArtists

                delegate: Item {
                    id: muted

                    required property string modelData

                    width: parent.width
                    height: 32

                    Text {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(0, parent.width - 110)

                        text: muted.modelData
                        elide: Text.ElideRight
                        color: ui.text
                        font.pixelSize: ui.fontSize
                    }

                    EditorButton {
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter

                        label: qsTr("Unmute")
                        onClicked: settings.unmuteArtist(muted.modelData)
                    }
                }
            }
        }
    }

    // --- Screen -------------------------------------------------------------

    Component {
        id: screenPage

        Column {
            spacing: 14

            SettingsHeading {
                width: parent.width
                title: qsTr("Display")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("Which display the lyrics and the full screen are on. The primary "
                           + "one unless you say otherwise.")
            }

            EditorChoice {
                width: parent.width

                says: qsTr("Display")
                options: machine.screenLabels
                value: machine.screenLabels[machine.availableScreens.indexOf(settings.screenName)] || ""

                onChosen: function(label) {
                    const index = machine.screenLabels.indexOf(label);
                    settings.screenName = index >= 0 ? machine.availableScreens[index] : "";
                }
            }
        }
    }

    // --- General ------------------------------------------------------------

    Component {
        id: generalPage

        Column {
            spacing: 14

            SettingsHeading {
                width: parent.width
                title: qsTr("General")
            }

            SettingsSwitch {
                width: parent.width

                label: qsTr("Start when I log in")
                note: machine.autostartSupported
                      ? qsTr("It starts quietly, with only its icon beside the clock.")
                      : qsTr("This desktop offers nowhere to put a login entry.")
                enabled: machine.autostartSupported
                checked: settings.startOnLogin
                onToggled: function(state) { settings.startOnLogin = state; }
            }

            SettingsSwitch {
                objectName: "checkForUpdates"
                width: parent.width

                label: qsTr("Tell me when there is a new version")
                note: qsTr("It asks GitHub once a day, and sends nothing about you or your music. "
                           + "Nothing is installed by itself.")
                checked: settings.checkForUpdates
                onToggled: function(state) { settings.checkForUpdates = state; }
            }

            SettingsSwitch {
                objectName: "pauseBehindWindows"
                width: parent.width

                label: qsTr("Pause behind maximised windows")
                note: qsTr("Stops drawing while a maximised window hides the desktop, to save "
                           + "power. Behind a game or a full-screen video it always stops.")
                checked: settings.pauseBehindWindows
                onToggled: function(state) { settings.pauseBehindWindows = state; }
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Pictures to share")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("Makes a large, sharp picture of the card, the wallpaper or the full "
                           + "screen with one line of the song, to copy or save. It is sent nowhere.")
            }

            EditorKeyField {
                id: shareKey

                objectName: "shareKey"
                width: parent.width
                visible: share.hasKeys
                value: settings.shareKey
                onChoosingChanged: {
                    share.choosingKey = choosing;
                    screenShow.choosingKey = choosing;
                }
                onChosen: function(value) { settings.shareKey = value; }
            }

            SettingsNote {
                objectName: "shareKeyNote"
                width: parent.width
                visible: share.hasKeys
                color: shareKey.refused || (settings.shareKey !== "" && !share.keyWorks && !shareKey.choosing)
                       ? ui.ledRed : ui.textDim
                text: shareKey.refused ? qsTr("Pick a function key, or hold Ctrl or Alt with another one.")
                    : settings.shareKey !== "" && !share.keyWorks && !shareKey.choosing
                      ? qsTr("Another application already uses this key. Choose a different one.")
                      : qsTr("Opens the picture of what is on from any window.")
            }

            EditorButton {
                objectName: "makePicture"
                label: qsTr("Make a picture now")
                onClicked: share.show()
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Housekeeping")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("Lyrics that have been found are kept on this computer only, so that a "
                           + "song played again needs no lookup. A song not played for a week is "
                           + "forgotten. Settings are kept separately and are not touched.")
            }

            // Asked twice, like the reset below, and said when it is done:
            // there is nothing else on the page to see it by.
            Row {
                id: cacheRow

                property bool asking: false
                property bool emptied: false

                spacing: 8

                EditorButton {
                    objectName: "emptyCache"
                    visible: !cacheRow.asking
                    enabled: !cacheRow.emptied
                    label: cacheRow.emptied ? qsTr("The lyrics cache is empty") : qsTr("Empty the lyrics cache")
                    onClicked: cacheRow.asking = true
                }

                EditorButton {
                    objectName: "emptyCacheSure"
                    visible: cacheRow.asking
                    primary: true
                    label: qsTr("Yes, empty it")
                    onClicked: {
                        cacheRow.asking = false;
                        cacheRow.emptied = true;
                        machine.requestClearCache();
                    }
                }

                EditorButton {
                    visible: cacheRow.asking
                    label: qsTr("Cancel")
                    onClicked: cacheRow.asking = false
                }
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("If something goes wrong")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("What the application does is written to a log on this computer. It is "
                           + "sent nowhere, and is the first thing to look at when it misbehaves.")
            }

            EditorButton {
                label: qsTr("Open the log folder")
                onClicked: machine.openLogFolder()
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Reset")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("Puts every lyric style, card and theme back to how it came, and takes "
                           + "the card and the theme in use away. What you changed on them is "
                           + "lost. The settings on these pages stay as they are.")
            }

            // Asked twice: what was kept for the styles not in use does not
            // come back with an undo.
            Row {
                id: resetRow

                property bool asking: false

                spacing: 8

                EditorButton {
                    objectName: "resetEverything"
                    visible: !resetRow.asking
                    label: qsTr("Reset everything")
                    enabled: !editor.isDefault
                    onClicked: resetRow.asking = true
                }

                EditorButton {
                    objectName: "resetEverythingSure"
                    visible: resetRow.asking
                    primary: true
                    label: qsTr("Yes, reset everything")
                    onClicked: {
                        resetRow.asking = false;
                        editor.resetAll();
                    }
                }

                EditorButton {
                    visible: resetRow.asking
                    label: qsTr("Cancel")
                    onClicked: resetRow.asking = false
                }
            }
        }
    }

    // --- About --------------------------------------------------------------

    Component {
        id: aboutPage

        Column {
            id: about

            // The licences in full are long, and few come here for them.
            property bool reading: false

            spacing: 14

            SettingsHeading {
                width: parent.width
                title: qsTr("About")
            }

            Text {
                text: "LyricsBackdrop " + Qt.application.version
                color: ui.text
                font.pixelSize: ui.fontSize
                font.weight: Font.DemiBold
            }

            EditorButton {
                objectName: "getNewVersion"
                visible: machine.newVersion !== ""
                primary: true
                label: qsTr("Get version %1").arg(machine.newVersion)
                onClicked: machine.requestNewVersion()
            }

            SettingsNote {
                width: parent.width
                text: qsTr("Shows the words of the song you are playing on your wallpaper, in "
                           + "time with it.")
            }

            // Named here so that whoever publishes a changed version has to go
            // on naming the author in it, as the licence asks of what a
            // program shows of itself.
            SettingsNote {
                objectName: "copyright"
                width: parent.width
                text: qsTr("LyricsBackdrop by Mutaf, copyright 2026. Free software "
                           + "under the GNU General Public License 3, with no warranty. You may "
                           + "share and change it under the same licence, which is in the "
                           + "licenses folder beside the program.")
            }

            EditorButton {
                label: qsTr("Open the source code")
                onClicked: Qt.openUrlExternally("https://github.com/SMutaf/LyricsBackdrop")
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Where the words come from")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("The title, artist, album and length of a song are sent to LRCLIB, a "
                           + "free public service, and it answers with the words. When it is not "
                           + "clear whether something is music, its title and artist are sent to "
                           + "MusicBrainz to ask. Neither is part of this application, and the "
                           + "words belong to those who wrote them.")
            }

            EditorButton {
                label: qsTr("Open lrclib.net")
                onClicked: Qt.openUrlExternally("https://lrclib.net")
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("What it is built with")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("Qt, used under the LGPL; Real-ESRGAN, which makes small covers "
                           + "large; and the work of the others named in the notices.")
            }

            EditorButton {
                objectName: "readNotices"
                label: about.reading ? qsTr("Close the notices") : qsTr("Read the notices")
                onClicked: about.reading = !about.reading
            }

            Loader {
                width: parent.width
                active: about.reading
                visible: active

                sourceComponent: Text {
                    objectName: "notices"
                    text: machine.notices()
                    textFormat: Text.MarkdownText
                    wrapMode: Text.Wrap
                    color: ui.textDim
                    font.pixelSize: ui.fontSize
                }
            }

            Text {
                objectName: "madeBy"
                topPadding: 18
                text: "Made by Mutaf"
                color: ui.text
                font.pixelSize: ui.fontSize
                font.weight: Font.DemiBold
            }
        }
    }
}
