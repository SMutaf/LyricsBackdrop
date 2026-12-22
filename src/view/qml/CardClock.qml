import QtQuick

// How long the song has been on, how long it is and how long is left, for a
// card that says so. By the song and not by its words; how long it is and
// what is left are empty for a song whose player does not say.
QtObject {
    id: clock

    property var card: null
    property bool on: true

    property string now: ""
    property string left: ""
    readonly property real lengthMs: clock.card !== null && clock.card.song !== null
                                     && clock.card.song.trackDurationMs > 0 ? clock.card.song.trackDurationMs : 0
    readonly property string length: clock.lengthMs > 0 ? clock.minutes(clock.lengthMs) : ""

    // Both, the way a player writes them, or the one there is.
    function both(between) {
        return clock.now === "" || clock.length === "" ? clock.now : clock.now + between + clock.length;
    }

    function minutes(ms) {
        const seconds = Math.max(0, Math.floor(ms / 1000));
        const rest = seconds % 60;
        return Math.floor(seconds / 60) + ":" + (rest < 10 ? "0" : "") + rest;
    }

    function read() {
        const song = clock.card !== null ? clock.card.song : null;
        if (song === null || song.positionNowMs === undefined) {
            clock.now = "";
            clock.left = "";
            return;
        }
        // Never past its end, which a player slow to say it has gone on to
        // the next would have it.
        const at = clock.lengthMs > 0 ? Math.min(song.positionNowMs(), clock.lengthMs) : song.positionNowMs();
        clock.now = clock.minutes(at);
        // What is left is what the two seen beside it leave.
        clock.left = clock.lengthMs > 0
                     ? clock.minutes((Math.floor(clock.lengthMs / 1000) - Math.floor(at / 1000)) * 1000) : "";
    }

    property Timer tick: Timer {
        interval: 250
        repeat: true
        // Not by whether this is seen: a card is drawn out of sight and shown
        // as a picture.
        running: clock.on && clock.card !== null && clock.card.visible
        triggeredOnStart: true
        onTriggered: clock.read()
    }
}
