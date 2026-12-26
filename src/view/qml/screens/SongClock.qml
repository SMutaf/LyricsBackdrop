import QtQuick

// A time of its own for what lives in a screen through a whole song: it goes on with the
// song's but does not jump with it, and runs out softly when the song is paused.
QtObject {
    id: root

    required property var s

    // In seconds, from wherever the song was when it set off.
    property real now: 0

    // With every step it takes, after `now` has moved.
    signal stepped(real seconds)

    property real last: 0
    property real owed: 0
    property bool off: false

    function place() { return root.s.t + root.s.held * (1 - root.s.held / 3); }

    function move() {
        const at = root.place(), gone = at - root.last;
        root.last = at;
        if (!root.off) {
            root.now = Math.max(0, at);
            root.off = root.s.playing && gone > 0 && gone < 0.5;
            return;
        }
        // A little back is waited for: it is the player putting itself right.
        root.owed = Math.abs(gone) < 0.5 ? root.owed + gone : 0;
        if (root.owed > 0) {
            const seconds = root.owed;
            root.owed = 0;
            root.now += seconds;
            root.stepped(seconds);
        }
    }

    property var song: Connections {
        target: root.s
        function onTChanged() { root.move(); }
        function onHeldChanged() { root.move(); }
    }

    Component.onCompleted: { root.last = root.place(); root.now = Math.max(0, root.last); }
}
