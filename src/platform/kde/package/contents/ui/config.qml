import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import QtQuick.Dialogs as Dialogs
import org.kde.kirigami as Kirigami

// The plugin's page in Plasma's wallpaper settings.
//
// Everything here is about the wallpaper underneath. How the lyrics
// themselves look belongs to the application's own settings window, so that
// a theme chosen there applies whether the view is on a desktop or in a
// window.
ColumnLayout {
    id: root

    // Plasma reads these back out of the page when it saves.
    property alias cfg_PreservedWallpaper: wallpaperField.text
    property alias cfg_SocketName: socketField.text
    property alias cfg_ShowWaitingMessage: waitingBox.checked
    property int cfg_FillMode
    property color cfg_Color

    Kirigami.FormLayout {
        Layout.fillWidth: true

        RowLayout {
            Kirigami.FormData.label: i18n("Picture:")

            Controls.TextField {
                id: wallpaperField

                Layout.fillWidth: true
                placeholderText: i18n("No picture; the colour below is used")
            }

            Controls.Button {
                icon.name: "document-open"
                text: i18n("Browse…")
                onClicked: pictureDialog.open()
            }
        }

        Controls.Label {
            text: i18n("The application fills this in with the wallpaper you had before "
                       + "switching, so your desktop keeps its picture.")
            wrapMode: Text.WordWrap
            opacity: 0.7
            Layout.maximumWidth: Kirigami.Units.gridUnit * 24
        }

        Controls.ComboBox {
            id: fillModeBox

            Kirigami.FormData.label: i18n("Positioning:")

            textRole: "label"
            model: [
                { label: i18n("Scaled and cropped"), value: 2 },
                { label: i18n("Scaled"), value: 0 },
                { label: i18n("Scaled, keep proportions"), value: 1 },
                { label: i18n("Centred"), value: 6 },
                { label: i18n("Tiled"), value: 3 }
            ]

            onActivated: root.cfg_FillMode = model[currentIndex].value

            Component.onCompleted: {
                for (let index = 0; index < model.length; ++index) {
                    if (model[index].value === root.cfg_FillMode) {
                        currentIndex = index;
                        return;
                    }
                }
            }
        }

        Controls.Button {
            id: colorButton

            Kirigami.FormData.label: i18n("Colour:")

            implicitWidth: Kirigami.Units.gridUnit * 3
            onClicked: colorDialog.open()

            Rectangle {
                anchors.fill: parent
                anchors.margins: Kirigami.Units.smallSpacing
                color: root.cfg_Color
                radius: 2
            }
        }

        Controls.CheckBox {
            id: waitingBox

            Kirigami.FormData.label: i18n("While not running:")
            text: i18n("Say that the application is not running")
        }

        Controls.TextField {
            id: socketField

            Kirigami.FormData.label: i18n("Connect to:")
            Layout.fillWidth: true
            placeholderText: "lyrics-wallpaper-state"
        }

        Controls.Label {
            text: i18n("Only worth changing if you run more than one copy of the application.")
            wrapMode: Text.WordWrap
            opacity: 0.7
            Layout.maximumWidth: Kirigami.Units.gridUnit * 24
        }
    }

    Item {
        Layout.fillHeight: true
    }

    Dialogs.FileDialog {
        id: pictureDialog

        title: i18n("Choose a picture")
        nameFilters: [i18n("Images (*.png *.jpg *.jpeg *.webp *.bmp)")]
        onAccepted: wallpaperField.text = selectedFile
    }

    Dialogs.ColorDialog {
        id: colorDialog

        selectedColor: root.cfg_Color
        onAccepted: root.cfg_Color = selectedColor
    }
}
