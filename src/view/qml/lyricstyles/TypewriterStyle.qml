import QtQuick

import "linestyle.js" as LineStyle

// The line typed out when it starts, with the line before it fading above.
//
// Only when a line is sung is known, not when each of its words is, so the
// typing does not pretend to follow the singing: it starts with the line
// and runs at a typist's speed, about forty characters a second and never
// more than a little over a second, so the line is whole on the screen long
// before it is done being sung. The caret holds while it types, blinks a few
// times when it is done and goes, so nothing on the desktop blinks all day.
Item {
    id: root

    property var host: null

    readonly property var lyrics: host ? host.lyrics : null
    readonly property var words: host ? host.words : null

    visible: host !== null
    clip: true

    property real revealed: 1.0

    // Typed in a terminal: broken over rows where it is long, and its caret a
    // block standing after the last letter for as long as the line does.
    readonly property bool alone: root.words !== null && root.words.card !== undefined && root.words.card !== null
                                  && root.words.card.alone === true

    // How long the line takes to type: twenty-five milliseconds a character,
    // between a quarter of a second and one and a quarter.
    readonly property int typingMs: Math.max(250, Math.min(1250, root.currentText.length * 25))

    onCurrentTextChanged: {
        if (!root.host || !root.host.moves || root.currentText === "") {
            typing_.stop();
            root.revealed = 1.0;
            root.blinking = false;
            return;
        }
        typing_.restart();
    }

    // Whether the caret is in its last few blinks, after the typing.
    property bool blinking: false

    SequentialAnimation {
        id: typing_

        ScriptAction { script: root.blinking = false }
        NumberAnimation { target: root; property: "revealed"; from: 0; to: 1; duration: root.host.timed(root.typingMs) }
        ScriptAction { script: root.blinking = true }
    }

    readonly property string currentText: {
        if (!lyrics || lyrics.activeLineIndex < 0
                || lyrics.activeLineIndex >= lyrics.lines.length) {
            return "";
        }
        return lyrics.lines[lyrics.activeLineIndex];
    }

    readonly property string previousText: {
        if (!lyrics) {
            return "";
        }
        const previous = lyrics.activeLineIndex - 1;
        return previous >= 0 && previous < lyrics.lines.length ? lyrics.lines[previous] : "";
    }

    // The part of the line that has been sung, to the nearest character. A
    // line nobody has reached yet shows nothing rather than everything.
    readonly property string typed: {
        const whole = root.currentText;
        const upTo = Math.round(Math.max(0, Math.min(1, root.revealed)) * whole.length);
        return whole.substring(0, upTo);
    }

    Column {
        id: lines

        width: parent.width
        anchors.verticalCenter: parent.verticalCenter

        // Two lines taller than the box -- in a short card -- are set
        // smaller together, rather than the lower one losing its tails.
        scale: lines.height > root.height && lines.height > 0 ? root.height / lines.height : 1.0

        spacing: root.words ? root.words.lineSpacingPx : 0

        // What was just sung, on its way out.
        StyledLine {
            width: parent.width

            // A card that shows it in a place of its own asks for none here.
            visible: root.previousText !== "" && !root.alone
            opacity: root.words.inactiveOpacity

            words: root.words
            text: root.previousText
            color: root.words.inactiveColor

            pixelSize: Math.round(root.words.fontSizePx * root.words.inactiveScale)
        }

        Item {
            width: parent.width
            height: root.alone ? block.height : typing.height

            Text {
                id: block
                objectName: root.alone ? "lineLabel" : ""

                visible: root.alone
                width: parent.width
                text: root.alone ? root.typed + (root.words.showCaret && root.currentText !== "" ? "\u2588" : "") : ""
                textFormat: Text.PlainText
                color: root.host.activeColor
                wrapMode: Text.Wrap
                maximumLineCount: root.words.maxWrappedRows
                elide: Text.ElideRight
                lineHeight: root.words.leading !== undefined ? root.words.leading : 1
                font.family: root.words.fontFamily
                font.weight: root.words.fontWeight
                font.pixelSize: root.alone ? fitted.size : 10
                font.letterSpacing: (root.words.tracking !== undefined ? root.words.tracking : 0) * fitted.size
            }
            // The whole line's size, so that it does not change as it is typed.
            FontMetrics {
                id: fitted

                readonly property int size: root.alone
                    ? LineStyle.fitSize(fitted, root.currentText + "\u2588", root.words.fontSizePx,
                                        { width: root.width, height: root.height, rows: root.words.maxWrappedRows,
                                          lineHeight: 1, smallest: Math.round(root.words.fontSizePx * 0.5) }) : 10

                font.family: root.words.fontFamily
                font.weight: root.words.fontWeight
                font.pixelSize: root.words.fontSizePx
            }

            StyledLine {
                id: typing

                visible: !root.alone
                width: parent.width

                words: root.words
                text: root.typed
                color: root.host.activeColor

                pixelSize: Math.round(root.words.fontSizePx * root.words.activeScale)
            }

            // The caret sits where the typing has reached, which is the end
            // of the text rather than the end of the line. Measured rather
            // than placed by the layout, so it never pushes the words it
            // follows along as it blinks.
            TextMetrics {
                id: typed

                text: root.typed
                font: typing.font
            }

            Rectangle {
                id: caret

                x: {
                    const where = root.words.textAlignment;
                    if (where === "left") {
                        return typed.width;
                    }
                    if (where === "right") {
                        return parent.width;
                    }
                    return (parent.width + typed.width) / 2;
                }

                y: Math.max(0, (typing.height - height) / 2)

                width: Math.max(1, Math.round(typing.pixelSize * 0.07))
                height: Math.round(typing.pixelSize * 1.1)

                // One row only: a caret measured along a line that has
                // wrapped would sit on the wrong row.
                visible: root.words.showCaret && root.currentText !== "" && !root.alone
                         && typed.width <= parent.width
                         && (root.revealed < 1 || root.blinking)

                color: root.host.activeColor

                // Steady while it types; then three blinks, and gone.
                SequentialAnimation on opacity {
                    running: root.blinking && root.host.moves
                    loops: 1

                    NumberAnimation { to: 0.0; duration: 120 }
                    PauseAnimation { duration: 410 }
                    NumberAnimation { to: 1.0; duration: 120 }
                    PauseAnimation { duration: 410 }
                    NumberAnimation { to: 0.0; duration: 120 }
                    PauseAnimation { duration: 410 }
                    NumberAnimation { to: 1.0; duration: 120 }
                    PauseAnimation { duration: 410 }
                    NumberAnimation { to: 0.0; duration: 120 }
                    PauseAnimation { duration: 410 }
                    NumberAnimation { to: 1.0; duration: 120 }
                    PauseAnimation { duration: 410 }
                    ScriptAction { script: { root.blinking = false; caret.opacity = 1.0; } }
                }
            }
        }
    }
}
