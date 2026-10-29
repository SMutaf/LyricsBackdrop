#pragma once

#include <QtGlobal>

namespace lw::style {

// How a record turns.
//
// The speed a user can reach is here; how long it takes to get there is not.
// A record that reached its speed the instant the music started would read as
// a picture being rotated, which is the one thing this must not look like.
struct SpinSettings {
    // Turns a minute. A real record does thirty-three and a third; slower is
    // calmer, which is what this is for.
    qreal turnsPerMinute = 24.0;

    [[nodiscard]] bool isUsable() const;
};

// A record, turning.
//
// It has a speed rather than an angle: the angle is what the speed has added
// up to. Starting and stopping are the whole point — the speed rises towards
// full while something is playing and falls back towards nothing when it
// stops, each over about a second, so the record spins up and runs down the
// way a turntable does.
//
// There is no drawing here and no clock of its own: it is moved on by
// whoever is drawing it, by however long has passed.
class SpinningRecord {
public:
    // How long it takes to reach speed and to come to a stop. Not settings:
    // a record that stopped in a tenth of a second is a record nobody
    // believes, and one that took ten would be a joke of a different kind.
    static constexpr int kSpinUpMs = 1100;
    static constexpr int kSpinDownMs = 1500;

    SpinningRecord() = default;

    void configure(const SpinSettings& settings);
    [[nodiscard]] SpinSettings settings() const;

    // Back to a standstill, at the angle it was left at: a record put back
    // on the turntable is not wound back to the beginning.
    void stop();

    // Moves it on. Playing winds it up; anything else lets it run down.
    void advance(bool playing, int elapsedMs);

    // Where it has turned to, in degrees, always between nought and a full
    // turn so that a record left running all day is as exact as one just
    // started.
    [[nodiscard]] qreal angleDegrees() const;

    // How fast it is turning, from standing still to full speed. What a
    // needle resting on it would follow, and what says whether anything is
    // still moving.
    [[nodiscard]] qreal speed() const;

    // True while it is standing still and nothing is winding it up, which is
    // when whoever is drawing it can stop.
    [[nodiscard]] bool isAtRest() const;

private:
    SpinSettings m_settings;

    qreal m_angleDegrees = 0.0;
    qreal m_speed = 0.0;
};

}  // namespace lw::style
