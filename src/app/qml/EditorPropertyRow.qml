import QtQuick

// One property of the style document, with whatever control its type calls
// for.
//
// Everything here comes from the schema: the name beside the control, the
// range the slider runs over, the values a choice offers. Adding a property
// to the schema adds a row to this panel and nothing has to be written for
// it. Adding a new kind of property is the one thing that reaches this file,
// and then only as another case below.
Item {
    id: root

    // Filled in from the model's roles.
    required property string layerId
    required property string key
    required property string type

    // A particular control the schema asked for, or empty for whatever the
    // type calls for.
    required property string control

    required property string label
    required property string unit
    required property var options
    required property real minimum
    required property real maximum
    required property real step
    required property var value
    required property bool isDefault

    // The heading of the run of rows this one starts, if it starts one: the
    // record and the sleeve, say, inside a section that has both.
    required property string layerLabel
    required property bool startsHeading
    readonly property int headingHeight: root.startsHeading && !root.onTheCanvas ? 30 : 0

    // A property with no row of its own: a shape that is edited by being
    // dragged on the preview, or a choice made from cards above these
    // settings rather than from a row of names.
    readonly property bool onTheCanvas: root.control === "canvas"
                                        || root.control === "cards"

    visible: !root.onTheCanvas
    implicitHeight: root.onTheCanvas ? 0 : root.headingHeight + header.height + 6 + controlLoader.height + 18

    EditorPalette { id: ui }

    // A box that shows one line at a time is as tall as so many rows, and
    // those are the rows above the line and below it together: the one
    // number is written as the two the box is measured in.
    readonly property bool asRows: root.control === "rows"
    readonly property int rowsAbove: root.asRows && editor.style.lyrics.linesAbove !== undefined
                                     ? Number(editor.style.lyrics.linesAbove) : 0
    readonly property int rows: root.rowsAbove + 1 + Number(root.value)

    function setRows(amount) {
        const total = Math.max(1, Math.round(amount));
        const above = Math.floor((total - 1) / 2);
        editor.setValue(root.layerId, "linesAbove", above);
        editor.setValue(root.layerId, root.key, total - 1 - above);
    }

    // Whole numbers as they are, fractions to two places, so a readout does
    // not turn 0.38 into 0.3800000000000001.
    function readable(amount) {
        if (root.type === "int") {
            return Math.round(amount).toString();
        }
        return Number(amount).toFixed(2);
    }

    Text {
        visible: root.headingHeight > 0
        y: 8

        text: root.layerLabel
        color: ui.textDim
        font.family: ui.monoFont
        font.pixelSize: 10
        font.capitalization: Font.AllUppercase
        font.letterSpacing: ui.labelSpacing
    }

    // A changed setting is marked down its left edge, so a section can be
    // scanned for what has been touched.
    Rectangle {
        x: -10
        y: root.headingHeight + 2
        width: 2
        height: Math.max(0, parent.height - root.headingHeight - 14)
        radius: 1
        color: ui.accent
        visible: !root.isDefault && !root.onTheCanvas
    }

    Item {
        id: header

        y: root.headingHeight
        width: parent.width
        height: 22

        Text {
            anchors.left: parent.left
            anchors.right: readout.left
            anchors.rightMargin: 8
            anchors.verticalCenter: parent.verticalCenter

            text: root.label
            elide: Text.ElideRight
            color: root.isDefault ? ui.textDim : ui.text
            font.pixelSize: 12
        }

        // The value, in figures that line up.
        EditorLcd {
            id: readout

            anchors.right: revert.left
            anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter

            visible: root.type === "int" || root.type === "real"
            width: visible ? implicitWidth : 0
            text: root.asRows ? root.rows + " " + (root.rows === 1 ? qsTr("row") : qsTr("rows"))
                              : root.key === "widthFraction" ? Math.round(Number(root.value) * 100) + " %"
                              : root.readable(root.value) + (root.unit === "" ? "" : " " + root.unit)
        }

        // Offered only once there is something to put back, so a panel of
        // untouched properties is not a panel of little buttons.
        Item {
            id: revert

            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter

            width: 18
            height: 18
            visible: !root.isDefault

            Text {
                anchors.centerIn: parent
                text: "↺"
                color: revertArea.containsMouse ? ui.accent : ui.textDim
                font.pixelSize: 14
            }

            EditorPress {
                id: revertArea

                anchors.fill: parent
                says: qsTr("Reset %1").arg(root.label)
                onClicked: {
                    if (root.asRows) {
                        editor.resetValue(root.layerId, "linesAbove");
                    }
                    editor.resetValue(root.layerId, root.key);
                }
            }
        }
    }

    Loader {
        id: controlLoader

        width: parent.width
        y: header.y + header.height + 6

        sourceComponent: {
            // A property may ask for a better control than its type alone
            // would give. Anything that does not is built from the type, so
            // adding a property still reaches nothing here.
            switch (root.control) {
            case "canvas": return null;
            case "anchorGrid": return anchorGrid;
            case "alignment": return alignment;
            case "fontFamily": return fontFamily;
            case "rows": return rowSlider;
            case "wordSwitch": return wordSwitch;
            }

            // A choice shown as pictures of itself, from the folder named
            // after the colon.
            if (root.control.indexOf("pictures:") === 0) {
                return pictures;
            }

            switch (root.type) {
            case "bool": return toggle;
            case "int":
            case "real": return slider;
            case "color": return colour;
            case "enum": return choice;
            default: return words;
            }
        }
    }

    Component {
        id: anchorGrid

        EditorAnchorGrid {
            says: root.label
            options: root.options
            value: String(root.value)
            onChosen: function(chosen) { editor.setValue(root.layerId, root.key, chosen); }
        }
    }

    Component {
        id: alignment

        EditorAlignment {
            says: root.label
            options: root.options
            value: String(root.value)
            onChosen: function(chosen) { editor.setValue(root.layerId, root.key, chosen); }
        }
    }

    Component {
        id: fontFamily

        EditorFontField {
            value: String(root.value)
            onPicked: function(family) { editor.setValue(root.layerId, root.key, family); }
        }
    }

    Component {
        id: slider

        EditorSlider {
            says: root.label
            from: root.minimum
            to: root.maximum
            stepSize: root.step
            value: Number(root.value)

            onGestureStarted: editor.beginGesture()
            onGestureEnded: editor.endGesture()
            onMoved: function(amount) { editor.setValue(root.layerId, root.key, amount); }
        }
    }

    Component {
        id: rowSlider

        EditorSlider {
            says: root.label
            from: 1
            to: 25
            stepSize: 1
            value: root.rows

            onGestureStarted: editor.beginGesture()
            onGestureEnded: editor.endGesture()
            onMoved: function(amount) { root.setRows(amount); }
        }
    }

    Component {
        id: toggle

        EditorToggle {
            says: root.label
            checked: root.value === true
            onToggled: function(state) { editor.setValue(root.layerId, root.key, state); }
        }
    }

    // Going by the word, with what it takes for that to do anything: a song that says when
    // each is sung, and its not having been turned off for all of them.
    Component {
        id: wordSwitch

        Column {
            spacing: 4
            enabled: settings.wordByWord
            opacity: enabled ? 1.0 : 0.4

            EditorToggle {
                objectName: "styleWords"
                says: root.label
                checked: settings.wordByWord && root.value === true
                onToggled: function(state) { editor.setValue(root.layerId, root.key, state); }
            }

            SettingsNote {
                width: controlLoader.width
                text: settings.wordByWord
                      ? qsTr("For songs that say when each word is sung. The others, and every song with this off, are shown line by line.")
                      : qsTr("Turned off for everything in the settings, under Sync.")
                font.pixelSize: ui.smallFontSize
            }
        }
    }

    Component {
        id: choice

        EditorChoice {
            says: root.label
            options: root.options
            value: String(root.value)
            onChosen: function(chosen) { editor.setValue(root.layerId, root.key, chosen); }
        }
    }

    Component {
        id: pictures

        EditorPictureChoice {
            says: root.label
            options: root.options
            value: String(root.value)
            folder: root.control.slice("pictures:".length)
            onChosen: function(chosen) { editor.setValue(root.layerId, root.key, chosen); }
        }
    }

    Component {
        id: colour

        EditorColorField {
            says: root.label
            value: root.value
            onPicked: function(chosen) { editor.setValue(root.layerId, root.key, chosen); }
        }
    }

    Component {
        id: words

        EditorTextField {
            value: String(root.value)
            placeholder: qsTr("The system font")
            onEdited: function(typed) { editor.setValue(root.layerId, root.key, typed); }
        }
    }
}
