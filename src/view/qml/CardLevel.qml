import QtQuick

// How loud the music is, for a card's level lamps: quick to rise and slow to
// fall, as a meter's ballistics are, so the lamps follow the music without
// flickering to every hit. About 120 ms to come up and 600 ms to fall back.
//
// It moves only while it is on; off, it sinks to nought and stops.
QtObject {
    id: level

    property var rhythm: null
    property bool on: false

    // From nought to one.
    property real value: 0

    readonly property bool hearing: level.on && level.rhythm !== null && level.rhythm.active
    readonly property real heard: level.hearing
                                  ? Math.min(1, 0.7 * level.rhythm.bass + 0.45 * level.rhythm.mid
                                                + 0.25 * level.rhythm.treble)
                                  : 0

    property FrameAnimation follow: FrameAnimation {
        running: level.hearing || level.value > 0.002
        onTriggered: {
            // Time constants: a fifth of the time to rise and fall to 95%.
            const tau = level.heard > level.value ? 0.04 : 0.2;
            const step = 1 - Math.exp(-Math.max(0, frameTime) / tau);
            level.value = level.value + (level.heard - level.value) * step;
            if (!level.hearing && level.value <= 0.002) {
                level.value = 0;
            }
        }
    }
}
