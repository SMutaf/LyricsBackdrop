#pragma once

#include "core/i_rhythm_source.h"

#include <QList>
#include <QtGlobal>

namespace lw::style {

// What a Shadertoy shader is handed, moved on frame by frame: its clock and
// the sound.
//
// The clock is the song's: it runs while one plays and stands still while
// it is paused, so a shader that draws a scene over time picks up where it
// was rather than jumping. How fast is a setting, for a shader written to
// run slower or faster than the song wants it to.
//
// The sound is what Shadertoy puts in a texture of 512 by 2: a row of
// spectrum and a row of waveform, each from nothing to one. Not listening,
// the spectrum is nothing and the waveform a flat half.
class ShadertoyClock {
public:
    // How many values in each of the two rows.
    static constexpr int kWidth = 512;

    // And after the two rows, the drums: the kick, the snare, the hi-hat and
    // the beat, each from nothing to one. Not Shadertoy's; see lw_drums.
    static constexpr int kDrums = 4;
    static constexpr int kAudioSize = 2 * kWidth + kDrums;

    void setSpeed(qreal speed);

    // At most so many new pictures a second; nought for one every step.
    // Between them nothing it hands out changes -- not the time, not the
    // count, not the sound -- so nothing is drawn again.
    void setFrameRate(int framesPerSecond);

    // Moved on by that long. `playing` is the song playing; `active` is
    // anything being heard.
    void advance(const core::RhythmFrame& frame, bool active, bool playing, int elapsedMs);

    // Seconds since it started, how long the last step was, and how many
    // steps there have been.
    [[nodiscard]] qreal time() const;
    [[nodiscard]] qreal timeDelta() const;
    [[nodiscard]] int frameCount() const;

    // The two rows, spectrum first, 1024 values in all.
    [[nodiscard]] QList<float> audio() const;

    [[nodiscard]] bool isAtRest() const;

private:
    qreal m_speed = 1.0;
    int m_frameRate = 0;

    // The clock as it runs, and how long since a picture was last handed
    // out. What is handed out is copied from these when one is due.
    qreal m_running = 0.0;
    qreal m_owed = 0.0;
    qreal m_sinceShownMs = 0.0;
    bool m_playedSinceShown = false;

    qreal m_time = 0.0;
    qreal m_timeDelta = 0.0;
    int m_frame = 0;
    bool m_moving = false;

    // Whether the sound is still dying away after the music stopped, and
    // how long it has been since it was last worked out.
    bool m_fading = false;
    qreal m_sinceAudioMs = 0.0;
    QList<float> m_audio;
};

}  // namespace lw::style
