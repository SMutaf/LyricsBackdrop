import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Settings, and the short welcome the first run shows.
//
// Nothing here has a save button. Every control writes its setting as it is
// used and the application follows at once, so what is on screen is always
// what is in effect.
Item {
    id: root

    readonly property int spacing: 12
    readonly property int margin: 20

    // The welcome asks the two questions that cannot wait, and then gets out
    // of the way for good.
    Loader {
        anchors.fill: parent
        active: window.firstRun
        sourceComponent: welcome
        z: 1
    }

    Component {
        id: welcome

        Rectangle {
            color: palette.window

            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - root.margin * 2, 420)
                spacing: root.spacing * 2

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Lyrics on your wallpaper")
                    font.pixelSize: 24
                    font.bold: true
                    wrapMode: Text.WordWrap
                }

                Label {
                    Layout.fillWidth: true
                    text: qsTr("Play something and the words appear on your desktop, in time "
                               + "with the music. Two things to decide first.")
                    wrapMode: Text.WordWrap
                    opacity: 0.8
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: root.spacing
                    visible: window.plasmaPluginNeeded

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Choosing the wallpaper")
                        font.bold: true
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("On this desktop the lyrics are a wallpaper you choose. "
                                   + "Right-click the desktop, open Configure Desktop and "
                                   + "Wallpaper, and set Wallpaper type to Lyrics. Your "
                                   + "current wallpaper is kept and drawn underneath.")
                        wrapMode: Text.WordWrap
                        opacity: 0.8
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: root.spacing
                    visible: window.autostartSupported

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Starting with your session")
                        font.bold: true
                    }

                    CheckBox {
                        id: firstRunAutostart

                        text: qsTr("Start lyrics-wallpaper when I log in")
                        checked: settings.startOnLogin
                        onToggled: settings.startOnLogin = checked
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Off unless you say so. You can change it later in Settings.")
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                    }
                }

                Button {
                    Layout.alignment: Qt.AlignRight
                    text: qsTr("Done")
                    onClicked: window.finishFirstRun()
                }
            }
        }
    }

    ScrollView {
        anchors.fill: parent
        contentWidth: availableWidth

        ColumnLayout {
            width: root.width
            spacing: root.spacing * 2

            // --- Appearance -------------------------------------------------

            GroupBox {
                Layout.fillWidth: true
                Layout.margins: root.margin
                title: qsTr("Appearance")

                GridLayout {
                    anchors.fill: parent
                    columns: 2
                    columnSpacing: root.spacing
                    rowSpacing: root.spacing

                    Label { text: qsTr("Theme") }

                    ComboBox {
                        id: themeBox

                        Layout.fillWidth: true
                        model: window.availableThemes

                        Component.onCompleted: {
                            const index = model.indexOf(settings.themeName);
                            currentIndex = index >= 0 ? index : 0;
                        }
                        onActivated: settings.themeName = model[currentIndex]
                    }

                    Label { text: qsTr("Text size") }

                    RowLayout {
                        Layout.fillWidth: true

                        Slider {
                            Layout.fillWidth: true
                            from: 0
                            to: 120
                            stepSize: 1
                            value: settings.fontSizePx
                            onMoved: settings.fontSizePx = Math.round(value)
                        }

                        Label {
                            // Zero means the theme decides, which is worth
                            // saying rather than showing as "0 px".
                            text: settings.fontSizePx === 0
                                  ? qsTr("Theme default")
                                  : settings.fontSizePx + " px"
                            opacity: 0.7
                        }
                    }

                    Label { text: qsTr("Position") }

                    ComboBox {
                        id: alignmentBox

                        Layout.fillWidth: true
                        textRole: "label"
                        model: [
                            { label: qsTr("Theme default"), value: "" },
                            { label: qsTr("Left"), value: "left" },
                            { label: qsTr("Centre"), value: "center" },
                            { label: qsTr("Right"), value: "right" }
                        ]

                        Component.onCompleted: {
                            for (let index = 0; index < model.length; ++index) {
                                if (model[index].value === settings.horizontalAlignment) {
                                    currentIndex = index;
                                    return;
                                }
                            }
                        }
                        onActivated: settings.horizontalAlignment = model[currentIndex].value
                    }

                    Label { text: qsTr("Lines above") }

                    SpinBox {
                        from: -1
                        to: 12
                        value: settings.linesAbove
                        onValueModified: settings.linesAbove = value
                        textFromValue: function(value) {
                            return value < 0 ? qsTr("Theme") : value.toString();
                        }
                    }

                    Label { text: qsTr("Lines below") }

                    SpinBox {
                        from: -1
                        to: 12
                        value: settings.linesBelow
                        onValueModified: settings.linesBelow = value
                        textFromValue: function(value) {
                            return value < 0 ? qsTr("Theme") : value.toString();
                        }
                    }
                }
            }

            // --- Sync -------------------------------------------------------

            GroupBox {
                Layout.fillWidth: true
                Layout.margins: root.margin
                title: qsTr("Sync")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: root.spacing

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("If the words arrive before or after the singing, shift them.")
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                    }

                    RowLayout {
                        Layout.fillWidth: true

                        Label { text: qsTr("Earlier") ; opacity: 0.7 }

                        Slider {
                            Layout.fillWidth: true
                            from: -3000
                            to: 3000
                            stepSize: 50
                            value: settings.manualOffsetMs
                            onMoved: settings.manualOffsetMs = Math.round(value)
                        }

                        Label { text: qsTr("Later") ; opacity: 0.7 }
                    }

                    RowLayout {
                        Layout.fillWidth: true

                        Label {
                            Layout.fillWidth: true
                            text: settings.manualOffsetMs === 0
                                  ? qsTr("No shift")
                                  : (settings.manualOffsetMs > 0
                                     ? qsTr("%1 ms later").arg(settings.manualOffsetMs)
                                     : qsTr("%1 ms earlier").arg(-settings.manualOffsetMs))
                        }

                        Button {
                            text: qsTr("Reset")
                            enabled: settings.manualOffsetMs !== 0
                            onClicked: settings.manualOffsetMs = 0
                        }
                    }
                }
            }

            // --- Sources ----------------------------------------------------

            GroupBox {
                Layout.fillWidth: true
                Layout.margins: root.margin
                title: qsTr("Sources")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: root.spacing

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Which player to follow when more than one is running. "
                                   + "Leave empty to follow whatever is playing.")
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                    }

                    TextField {
                        Layout.fillWidth: true
                        text: settings.preferredPlayer
                        placeholderText: qsTr("Follow whatever is playing")
                        onEditingFinished: settings.preferredPlayer = text
                    }
                }
            }

            // --- Lyrics sources ---------------------------------------------

            GroupBox {
                Layout.fillWidth: true
                Layout.margins: root.margin
                title: qsTr("Lyrics sources")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: root.spacing

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("All of these are asked at once and the best answer wins. "
                                   + "Turning one off makes lookups slightly quicker and "
                                   + "finds timed lyrics for fewer songs.")
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                    }

                    CheckBox {
                        text: qsTr("LRCLIB")
                        checked: settings.isLyricsSourceEnabled("lrclib")
                        onToggled: settings.setLyricsSourceEnabled("lrclib", checked)
                    }

                    CheckBox {
                        text: qsTr("NetEase Cloud Music (unofficial)")
                        checked: settings.isLyricsSourceEnabled("netease")
                        onToggled: settings.setLyricsSourceEnabled("netease", checked)
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("NetEase is reached through the interface its own website "
                                   + "uses, which carries no promise that it will keep "
                                   + "working. It holds timed lyrics for many songs LRCLIB "
                                   + "does not.")
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                    }
                }
            }

            // --- Notifications ----------------------------------------------

            GroupBox {
                Layout.fillWidth: true
                Layout.margins: root.margin
                title: qsTr("Notifications")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: root.spacing

                    CheckBox {
                        text: qsTr("Tell me when a song has no lyrics")
                        checked: settings.notificationsEnabled
                        onToggled: settings.notificationsEnabled = checked
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Only for music, and only once per song.")
                        wrapMode: Text.WordWrap
                        opacity: 0.7
                    }

                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Artists you have muted")
                        font.bold: true
                        visible: settings.mutedArtists.length > 0
                    }

                    Repeater {
                        model: settings.mutedArtists

                        delegate: RowLayout {
                            required property string modelData

                            Layout.fillWidth: true

                            Label {
                                Layout.fillWidth: true
                                text: parent.modelData
                                elide: Text.ElideRight
                            }

                            Button {
                                text: qsTr("Unmute")
                                onClicked: settings.unmuteArtist(parent.modelData)
                            }
                        }
                    }
                }
            }

            // --- Monitors ---------------------------------------------------

            GroupBox {
                Layout.fillWidth: true
                Layout.margins: root.margin
                title: qsTr("Monitors")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: root.spacing

                    ComboBox {
                        id: screenBox

                        Layout.fillWidth: true
                        model: window.availableScreens
                        displayText: currentIndex === 0 ? qsTr("Primary screen") : currentText

                        Component.onCompleted: {
                            const index = model.indexOf(settings.screenName);
                            currentIndex = index >= 0 ? index : 0;
                        }
                        onActivated: settings.screenName = model[currentIndex]
                    }
                }
            }

            // --- General ----------------------------------------------------

            GroupBox {
                Layout.fillWidth: true
                Layout.margins: root.margin
                title: qsTr("General")

                ColumnLayout {
                    anchors.fill: parent
                    spacing: root.spacing

                    CheckBox {
                        text: qsTr("Start when I log in")
                        enabled: window.autostartSupported
                        checked: settings.startOnLogin
                        onToggled: settings.startOnLogin = checked
                    }

                    Label {
                        Layout.fillWidth: true
                        text: window.autostartLocation
                        wrapMode: Text.WrapAnywhere
                        opacity: 0.6
                        font.pixelSize: 11
                        visible: window.autostartSupported
                    }

                    RowLayout {
                        Layout.fillWidth: true

                        Button {
                            text: qsTr("Empty the lyrics cache")
                            onClicked: window.requestClearCache()
                        }

                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Settings are kept separately and are not touched.")
                            wrapMode: Text.WordWrap
                            opacity: 0.7
                        }
                    }

                    Button {
                        text: qsTr("Open the log folder")
                        onClicked: window.openLogFolder()
                    }
                }
            }

            Item { Layout.preferredHeight: root.margin }
        }
    }
}
