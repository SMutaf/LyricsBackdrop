import QtQuick
import QtQuick.Controls.Basic

import "../view/screens/screens.js" as Screens
import "screen_sample.js" as Sample

// What there is to a screen besides which one: opening it, whether it goes by the word,
// the looks and the colours of the ones that have a choice of them, and the key that
// opens it from anywhere.
Item {
    id: root

    objectName: "screenMixer"

    // The property panel is asked for these by whatever drives the mixer.
    readonly property string topGroup: ""
    function reveal(group) {}

    readonly property var look: Screens.all[Screens.indexOf(settings.screenLook)]
    // The one with colours to choose, or none.
    readonly property string coloured: root.look.colours !== undefined ? root.look.id : ""
    // What has been chosen about it, and what it comes to: with the album's colours of
    // the song that is playing, or of the sample where there is none.
    readonly property var kept: settings.screenOptions[root.look.id] || ({})
    readonly property bool sampled: preview.lyrics.artworkUrl.toString() === ""
    readonly property var tones: root.sampled ? Screens.tonesOf(Sample.palette.map(c => Qt.color(c)), null)
                                              : Screens.tonesOf(preview.lyrics.artworkPalette, preview.lyrics.accentColor)
    readonly property bool night: Screens.isNight(new Date().getHours())
    readonly property var options: root.drawnWith(root.kept)
    // Some are drawn in one set of colours or another, and not in one's own of each.
    readonly property bool inSets: root.look.sets !== undefined
    readonly property var strips: Screens.stripsOf(root.look, root.options)
    readonly property var parts: root.look.colours === undefined || root.inSets ? []
        : root.look.colours.filter(part => Screens.isOffered(part, root.options))

    function drawnWith(kept) {
        return Screens.optionsOf(root.look, { [root.look.id]: kept }, root.tones, root.night);
    }
    // What one of its colours is when it is the album's, and when nobody chose it.
    function albumOf(part) { return root.drawnWith(Object.assign({}, root.kept, { [part.id]: "album" }))[part.id]; }
    function ownOf(part) { return root.drawnWith(Object.assign({}, root.kept, { [part.id]: undefined }))[part.id]; }
    function isAlbum(part) { return (root.kept[part.id] !== undefined ? root.kept[part.id] : part.own) === "album"; }

    // The one it comes with and a few strong ones, since each may have to fill the
    // display. No more than there is room for beside the album's.
    function swatchesFor(part, first) {
        const strong = ["#ffffff", "#111111", "#e2000f", "#ffd21f", "#1747e0", "#0a8f4e", "#ff6a13", "#ff9ec4"];
        return part.own === "album" ? strong.slice(0, 7)
                                    : [first].concat(strong.filter(c => !root.alike(c, first)).slice(0, 6));
    }
    // Two blacks beside each other look like one that is there twice.
    function alike(one, other) {
        const a = Qt.color(one), b = Qt.color(other);
        return Math.max(Math.abs(a.r - b.r), Math.abs(a.g - b.g), Math.abs(a.b - b.b)) < 0.1;
    }

    // A set by what the screen comes to in it, each colour that is told by it once.
    function shownIn(set) {
        const made = root.drawnWith({ look: root.kept.look, colours: set.id }), seen = [];
        for (const part of Screens.stripsOf(root.look, made)) {
            const colour = Qt.color(made[part]).toString();
            if (!seen.some(c => root.alike(c, colour))) { seen.push(colour); }
        }
        return { id: set.id, name: set.name, colours: seen };
    }

    EditorPalette { id: ui }

    // One of the colours, under what it is the colour of.
    component ColourLine: Column {
        id: colour

        property var part
        readonly property string first: Qt.color(root.ownOf(colour.part)).toString()
        // Kept as text, so that the swatches are not all made anew for a colour that
        // is the same as before.
        readonly property string swatches: root.swatchesFor(colour.part, colour.first).join(" ")

        width: parent.width
        spacing: 6

        Item {
            width: parent.width
            height: name.implicitHeight

            Text {
                id: name

                text: colour.part.name
                color: ui.text
                font.pixelSize: ui.fontSize
            }

            Text {
                anchors.right: parent.right
                anchors.baseline: name.baseline
                visible: field.fromAlbum || field.albumPointedAt
                text: qsTr("Album colour")
                color: ui.textDim
                font.pixelSize: ui.smallFontSize
            }
        }

        EditorColorField {
            id: field

            objectName: "screenColour-" + colour.part.id
            says: colour.part.name
            width: parent.width
            swatches: colour.swatches.split(" ")
            value: root.options[colour.part.id]
            offersAlbum: true
            opensOnOwn: false
            fromAlbum: root.isAlbum(colour.part)
            albumColour: root.albumOf(colour.part)
            onAlbumPicked: {
                if (colour.part.own === "album") {
                    settings.unsetScreenOption(root.coloured, colour.part.id);
                } else {
                    settings.setScreenOption(root.coloured, colour.part.id, "album");
                }
            }
            onPicked: function(chosen) {
                // The one it comes with is not a choice: it goes on following the rest.
                if (colour.part.own !== "album" && chosen.toString() === colour.first) {
                    settings.unsetScreenOption(root.coloured, colour.part.id);
                } else {
                    settings.setScreenOption(root.coloured, colour.part.id, chosen);
                }
            }
        }
    }

    component KeyLine: Item {
        id: line

        property string keys: ""
        property string does: ""

        width: parent.width
        height: 26

        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: line.does
            color: ui.text
            font.pixelSize: ui.fontSize
        }

        Text {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: line.keys
            color: ui.textDim
            font.pixelSize: ui.fontSize
        }
    }

    EditorFocusFollow { view: list }

    Flickable {
        id: list

        anchors.fill: parent

        contentWidth: width
        contentHeight: column.height + 2 * ui.pad
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: EditorScrollBar {}

        Column {
            id: column

            x: ui.pad
            y: ui.pad
            width: list.width - 2 * ui.pad
            spacing: 12

            EditorButton {
                objectName: "showScreen"
                width: parent.width
                height: 38
                label: qsTr("Show full screen")
                primary: true
                onClicked: screenShow.show()
            }

            SettingsNote {
                width: parent.width
                bottomPadding: 10
                text: qsTr("Covers the whole display with the screen chosen here. The wallpaper rests until it is closed.")
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Lyrics")
            }

            SettingsSwitch {
                objectName: "screenWords"
                width: parent.width
                enabled: settings.wordByWord
                label: qsTr("Word by word")
                note: settings.wordByWord
                      ? qsTr("For songs that say when each word is sung. The others, and every song with this off, are shown line by line.")
                      : qsTr("Turned off for everything in the settings, under Sync.")
                checked: settings.wordByWord && root.options.words
                onToggled: function(on) {
                    // Only the other way is a choice.
                    if (on) {
                        settings.unsetScreenOption(root.look.id, "words");
                    } else {
                        settings.setScreenOption(root.look.id, "words", false);
                    }
                }
            }

            Item { width: 1; height: 1 }

            SettingsHeading {
                width: parent.width
                title: qsTr("Look")
                visible: looks.visible
            }

            EditorPictureChoice {
                id: looks

                objectName: "screenLooks"
                says: qsTr("Look")
                width: parent.width
                visible: root.look.looks !== undefined
                // With the screen in the name, so that no look is ever sought among another's.
                options: visible ? root.look.looks.map(one => root.look.id + "/" + one.id) : []
                folder: "screen-looks"
                shape: 9 / 16
                value: root.look.id + "/" + root.options.look
                onChosen: function(path) {
                    const name = path.split("/").pop();
                    // The one it comes with is not a choice.
                    if (name === root.look.looks[0].id) {
                        settings.unsetScreenOption(root.look.id, "look");
                    } else {
                        settings.setScreenOption(root.look.id, "look", name);
                    }
                }
            }

            Item { width: 1; height: 1; visible: looks.visible }

            SettingsHeading {
                width: parent.width
                title: qsTr("Colour")
                visible: root.inSets ? sets.visible : root.coloured !== ""
            }

            EditorColourSets {
                id: sets

                objectName: "screenSets"
                says: qsTr("Colour")
                width: parent.width
                visible: root.strips.length > 0
                sets: (root.look.sets || []).concat([{ id: "album", name: qsTr("Album") }]).map(root.shownIn)
                value: Screens.setOf(root.look, root.kept)
                onChosen: function(name) {
                    // Along with any that were kept one by one. The set it comes with is not a choice.
                    settings.resetScreenColours(root.look.id);
                    if (name !== root.look.sets[0].id) {
                        settings.setScreenOption(root.look.id, "colours", name);
                    }
                }
            }

            Item { width: 1; height: 1; visible: sets.visible }

            // Made anew for each screen, so that a colour of one's own is open to
            // be seen on the one it was chosen for.
            Repeater {
                model: root.coloured !== "" && !root.inSets ? [root.coloured] : []

                delegate: Column {
                    objectName: "screenColours"
                    width: column.width
                    spacing: 12

                    // A white look beside the black one, for a screen that has both.
                    EditorChoice {
                        readonly property var names: [qsTr("Black"), qsTr("White")]

                        objectName: "screenTheme"
                        says: qsTr("Colour")
                        width: parent.width
                        visible: root.look.white !== undefined
                        options: names
                        value: names[root.options.white ? 1 : 0]
                        onChosen: function(name) { settings.setScreenOption(root.coloured, "white", name === names[1]); }
                    }

                    // Every one there is, and the ones of the other look out of sight,
                    // so that none is made anew while its picker is open.
                    Repeater {
                        model: root.look.colours.filter(part => part.name !== undefined)

                        delegate: ColourLine {
                            required property var modelData

                            part: modelData
                            visible: Screens.isOffered(modelData, root.options)
                        }
                    }

                    SettingsSwitch {
                        objectName: "screenSwap"
                        width: parent.width
                        visible: root.look.swap !== undefined
                        label: qsTr("Swap them with every line")
                        checked: root.options.swap === true
                        onToggled: function(on) { settings.setScreenOption(root.coloured, "swap", on); }
                    }

                    Flow {
                        width: parent.width
                        spacing: 8

                        EditorButton {
                            objectName: "albumScreenColours"
                            label: qsTr("All from the album")
                            visible: root.parts.length > 1
                            enabled: root.parts.some(part => !root.isAlbum(part))
                            onClicked: {
                                for (const part of root.parts) {
                                    settings.setScreenOption(root.coloured, part.id, "album");
                                }
                            }
                        }

                        EditorButton {
                            objectName: "resetScreenColours"
                            label: qsTr("Reset colours")
                            enabled: Object.keys(root.kept).some(name => name !== "look" && name !== "words")
                            onClicked: settings.resetScreenColours(root.coloured)
                        }
                    }

                    Item { width: 1; height: 1 }
                }
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("Key")
                visible: screenShow.hasKeys
            }

            EditorKeyField {
                id: key

                width: parent.width
                visible: screenShow.hasKeys
                value: settings.screenKey
                onChoosingChanged: {
                    screenShow.choosingKey = choosing;
                    share.choosingKey = choosing;
                }
                onChosen: function(value) { settings.screenKey = value; }
            }

            SettingsNote {
                objectName: "keyNote"
                width: parent.width
                bottomPadding: 10
                visible: screenShow.hasKeys
                color: key.refused || (settings.screenKey !== "" && !screenShow.keyWorks && !key.choosing) ? ui.ledRed : ui.textDim
                text: key.refused ? qsTr("Pick a function key, or hold Ctrl or Alt with another one.")
                    : settings.screenKey !== "" && !screenShow.keyWorks && !key.choosing
                      ? qsTr("Another application already uses this key. Choose a different one.")
                      : qsTr("Opens and closes the full screen from any window.")
            }

            SettingsHeading {
                width: parent.width
                title: qsTr("While it is open")
            }

            Column {
                width: parent.width

                KeyLine { does: qsTr("Another screen"); keys: qsTr("Left and right arrows") }
                KeyLine { does: qsTr("Close"); keys: qsTr("Esc or double click") }
            }
        }
    }
}
