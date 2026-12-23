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

    // What an empty screen name means, which is the setting's default.
    readonly property string primaryScreen: qsTr("Primary screen")

    readonly property var screenLabels: machine.availableScreens.map(function(name) {
        return name === "" ? root.primaryScreen : name;
    })

    function componentFor(id) {
        switch (id) {
        case "sync": return syncPage;
        case "players": return playersPage;
        case "alerts": return alertsPage;
        case "screen": return screenPage;
        case "general": return generalPage;
        }
        return null;
    }

    EditorPalette { id: ui }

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

                options: root.screenLabels
                value: settings.screenName === "" ? root.primaryScreen : settings.screenName

                onChosen: function(label) {
                    const index = root.screenLabels.indexOf(label);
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
                      ? machine.autostartLocation
                      : qsTr("This desktop offers nowhere to put a login entry.")
                enabled: machine.autostartSupported
                checked: settings.startOnLogin
                onToggled: function(state) { settings.startOnLogin = state; }
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Housekeeping")
            }

            SettingsNote {
                width: parent.width
                text: qsTr("Lyrics that have been found are kept on this computer only, so that a "
                           + "song played again needs no lookup. A song not played for a week is "
                           + "forgotten; a version you picked yourself stays until you empty the "
                           + "cache. Settings are kept separately and are not touched.")
            }

            Row {
                spacing: 8

                EditorButton {
                    label: qsTr("Empty the lyrics cache")
                    onClicked: machine.requestClearCache()
                }

                EditorButton {
                    label: qsTr("Open the log folder")
                    onClicked: machine.openLogFolder()
                }
            }

            SettingsNote {
                width: parent.width
                text: machine.logLocation
                font.pixelSize: ui.smallFontSize
                wrapMode: Text.WrapAnywhere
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
}
