import QtQuick

import "screens.js" as Screens

// One of the two turns a screen has on at a time: the one that is on and the one
// just leaving or, while nothing moves, the one that comes next. There are two of
// these for good and they take turns, so nothing is made or thrown away while a
// song plays.
Item {
    id: slot

    required property var s
    required property int index

    // How long the old one takes to go.
    property real hold: 0.24
    // Whether silences are drawn too, with the song's name for words.
    property bool rests: false
    // How much of it is seen, for a screen that fades it.
    property real fade: 1

    readonly property int n: slot.index === 0 ? slot.s.evenTurn : slot.s.oddTurn
    readonly property bool there: slot.n >= 0 && slot.n < slot.s.turns.length
    readonly property var it: slot.there ? slot.s.turns[slot.n] : Screens.nothing
    readonly property string text: !slot.there ? "" : slot.it.rest ? (slot.rests ? slot.s.restText : "") : slot.it.text

    // Not on yet, only being made ready.
    readonly property bool coming: slot.n > slot.s.k

    readonly property real age: slot.n === slot.s.k ? slot.s.age
                                                    : Math.max(0, Math.min(9, slot.s.t + slot.s.lead - slot.it.t))
    // The next line's moment is known, so the old one starts to go a little
    // before that one comes and is out of its way.
    readonly property real gone: Math.max(0, Math.min(1, slot.s.t + slot.s.lead - slot.it.end + 0.18))
    readonly property real leaving: Screens.clamp(slot.gone / slot.hold)

    width: slot.s.wide
    height: slot.s.high
    visible: slot.text !== "" && (slot.coming || (slot.leaving < 1 && slot.age > 0))
    // Too faint to be seen and just enough for its letters to be made: what is
    // hidden outright is not made until it is shown.
    opacity: slot.coming ? 0.0015 : slot.fade
}
