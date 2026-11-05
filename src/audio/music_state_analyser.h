#pragma once

#include "core/music_state.h"

#include <QtGlobal>

namespace lw::audio {

// What the music state is allowed to be sure about.
//
// The two sensitivities are the only numbers anybody should ever need to
// touch, and they exist because a build-up and a drop are judgements rather
// than measurements: one person's long swell is another's chorus arriving.
// Everything else here is a window length, and a window length is a
// statement about music rather than about taste.
struct MusicStateSettings {
    // How long "now" is, and how long "this song so far" is, for deciding
    // what counts as loud. The second one is the important one: a record
    // mastered quietly has to be able to reach the top of its own range.
    int shortWindowMs = 2500;
    int longWindowMs = 25000;

    // How eager the build-up and the drop are, from a tenth to ten. One is
    // what the numbers were chosen for; larger finds more.
    double buildUpSensitivity = 1.0;
    double dropSensitivity = 1.0;

    // Below this much energy, for a moment, nothing is playing.
    double silenceLevel = 0.015;

    [[nodiscard]] bool isUsable() const;
};

// How loud, how struck, how far into a swell, and whether that was a drop.
//
// It is a plain class with no clock and no thread of its own: whoever is
// measuring the sound hands it one analysis frame at a time along with how
// long since the last one. That is what lets a test play a minute of
// invented music through it in a millisecond and get exactly what a real
// minute would have given.
//
// Every threshold here adapts to the song. Nothing is compared against a
// fixed level, because a fixed level is a setting that is wrong for most
// records: what the analyser keeps is the quietest and the loudest this
// song has been lately, and everything is a position between those two.
class MusicStateAnalyser {
public:
    // How long a drop is held once it has been called, so that whoever
    // reads this at their own rate cannot step over it.
    static constexpr int kDropHoldMs = 180;

    // And how far the music has to calm down before another one can be
    // called, as a share of this song's range.
    static constexpr double kDropRearmsBelow = 0.45;

    MusicStateAnalyser() = default;

    void configure(const MusicStateSettings& settings);
    [[nodiscard]] MusicStateSettings settings() const;

    void reset();

    // One analysis frame: the three band levels, how much the spectrum
    // jumped since the last one, and how long ago that was.
    //
    // The last one in fractions of a millisecond, because neither an
    // analysis hop nor a sixtieth of a second is a whole number of them,
    // and rounding each one costs a second of drift a minute.
    void take(qreal bass, qreal mid, qreal treble, double jump, double elapsedMs);

    [[nodiscard]] core::MusicState state() const;

    // True only on the frame a drop was called, for whoever wants the
    // moment rather than the held value.
    [[nodiscard]] bool justDropped() const;

private:
    [[nodiscard]] static double followed(double held, double towards, double overMs, double byMs);

    MusicStateSettings m_settings;

    core::MusicState m_state;
    bool m_justDropped = false;

    // How loud it is now, over three lengths of "now": one short enough to
    // move on a bar, one a few seconds long, and one slower still. A
    // build-up is the middle one pulling away from the slow one.
    double m_quick = 0.0;
    double m_steady = 0.0;
    double m_slow = 0.0;

    // The quietest and loudest this song has been lately. Both follow the
    // music in one direction at once and crawl back in the other, which is
    // what makes the range this song's range rather than a meter's.
    double m_quiet = 0.0;
    double m_loud = 0.0;
    bool m_heardAnything = false;

    // The same idea for how struck the sound is: how much the spectrum is
    // jumping for how much of it there is, and the range that has taken.
    double m_struck = 0.0;
    double m_struckQuiet = 0.0;
    double m_struckLoud = 0.0;

    // And how hard it is being hit, over the same two lengths of now,
    // with the range that has taken. This is what a drop is heard as in a
    // track that was already percussive: not that it has become drums, but
    // that there are suddenly a great deal more of them.
    double m_hitQuick = 0.0;
    double m_hitSteady = 0.0;
    double m_hitQuiet = 0.0;
    double m_hitLoud = 0.0;

    // How far into a swell it is, kept rather than worked out fresh each
    // frame: a swell is energy climbing for several seconds, so one loud
    // bar must not be able to reach the top of it.
    double m_buildUp = 0.0;

    // How long the drop has left to be held, and whether another one may
    // be called at all yet.
    double m_dropHeldMs = 0.0;
    bool m_armed = true;

    // How long it has been too quiet to be playing.
    double m_quietForMs = 0.0;
};

}  // namespace lw::audio
