#include "audio/music_state_analyser.h"

#include <QLoggingCategory>

#include <algorithm>
#include <cmath>

namespace lw::audio {
namespace {

// Why a drop was or was not called. Four conditions have to agree, three of
// them are shares of a range the song itself set, and when one of them is
// the reason nothing happened there is no way to tell which from outside.
// Off unless somebody turns it on, and free when it is off.
Q_LOGGING_CATEGORY(logMusic, "lw.audio.music", QtWarningMsg)

// How long the three "now"s are, as shares of the short window. The quick
// one has to move inside a bar, the slow one has to not.
constexpr double kQuickShare = 0.10;
constexpr double kSlowShare = 2.6;

// How fast the quietest and loudest this song has been move towards the
// music, and how fast they crawl back away from it.
//
// Quickly, but not at once. Snapping the ceiling straight up to any new
// peak sounds reasonable and is the one thing that cannot be done: it makes
// the loudest moment of a song exactly as loud as the moment before it, so
// a floor falling in reads as no change at all. A second of lag is what
// turns a sudden rise back into a rise.
constexpr double kRangeFollowsOverMs = 1200.0;

// And the narrowest the range is allowed to be. A perfectly steady passage
// has no range at all, and every question here is asked as a share of it.
constexpr double kLeastSpan = 0.05;

// How far the steady energy must pull away from the slow energy, as a share
// of the song's range, for that to be a build-up worth calling one.
constexpr double kBuildUpSpan = 0.30;

// How long a swell has to have been swelling. A blip cannot get far up
// this in four hundred milliseconds, and that is the whole job: the
// difference between a crescendo and one loud bar is how long it lasts.
constexpr double kBuildUpOverMs = 1500.0;

// How far the instant has to pull away from the last couple of seconds, as
// a share of the song's range, for that to be a drop.
//
// Not how far intensity jumped. After a build-up the music is already at
// the top of its own range, so intensity is already one and cannot rise;
// what a floor falling in does is put this instant a long way above the
// seconds behind it, and that works whether or not anything led up to it.
constexpr double kDropJump = 0.30;

// And how far the hitting has to pull away from the last couple of
// seconds, the same way.
//
// This is the part that says drums rather than swell. It is a surge and not
// a level because a level cannot work: most dance music is percussive from
// the first bar, so "is it percussive" is true throughout and says nothing
// about where the drop is. What a drop does is put a great deal more
// hitting into one moment than the seconds before it had.
//
// And it is a share of how much hitting there already was, rather than of
// the song's range. A swell raises the hitting along with everything else,
// smoothly, and against a range that has collapsed around a quiet passage
// a smooth rise looks enormous -- which is how a four-second crescendo came
// to be called a drop. Against the seconds behind it, a crescendo is a
// fifth more hitting and a drop is twice as much.
constexpr double kDropHit = 0.9;
constexpr double kLeastHit = 1.0e-3;
constexpr double kDropAfterCalm = 0.62;

// How quiet, and for how long, is nothing playing.
constexpr double kSilentForMs = 350.0;

[[nodiscard]] double clamped(double value) {
    return std::clamp(value, 0.0, 1.0);
}

}  // namespace

bool MusicStateSettings::isUsable() const {
    return shortWindowMs > 0 && longWindowMs > shortWindowMs && buildUpSensitivity > 0.0 &&
           dropSensitivity > 0.0 && silenceLevel >= 0.0;
}

double MusicStateAnalyser::followed(double held, double towards, double overMs, double byMs) {
    if (overMs <= 0.0) {
        return towards;
    }

    // An exponential approach rather than a share of the gap each frame, so
    // that what a value does depends on how long has passed and not on how
    // often it is asked. The analysis hop and the screen do not agree about
    // that and never will.
    const double kept = std::exp(-byMs / overMs);
    return towards + (held - towards) * kept;
}

void MusicStateAnalyser::configure(const MusicStateSettings& settings) {
    if (!settings.isUsable()) {
        return;
    }

    m_settings = settings;
}

MusicStateSettings MusicStateAnalyser::settings() const {
    return m_settings;
}

void MusicStateAnalyser::reset() {
    m_state = {};
    m_justDropped = false;

    m_quick = 0.0;
    m_steady = 0.0;
    m_slow = 0.0;

    m_hitQuick = 0.0;
    m_hitSteady = 0.0;
    m_hitQuiet = 0.0;
    m_hitLoud = 0.0;

    m_quiet = 0.0;
    m_loud = 0.0;
    m_heardAnything = false;

    m_struck = 0.0;
    m_struckQuiet = 0.0;
    m_struckLoud = 0.0;

    m_buildUp = 0.0;
    m_dropHeldMs = 0.0;
    m_armed = true;
    m_quietForMs = 0.0;
}

void MusicStateAnalyser::take(qreal bass, qreal mid, qreal treble, double jump, double elapsedMs) {
    m_justDropped = false;

    if (elapsedMs <= 0.0) {
        return;
    }

    const double byMs = elapsedMs;
    const double shortMs = static_cast<double>(m_settings.shortWindowMs);
    const double longMs = static_cast<double>(m_settings.longWindowMs);

    // What there is to hear. Weighted towards the bottom because that is
    // what a room hears as loud, and because the top of the spectrum is
    // where the noise lives.
    const double energy = std::clamp(0.5 * bass + 0.35 * mid + 0.15 * treble, 0.0, 1.0);

    m_quick = followed(m_quick, energy, shortMs * kQuickShare, byMs);
    m_steady = followed(m_steady, energy, shortMs, byMs);
    m_slow = followed(m_slow, energy, shortMs * kSlowShare, byMs);

    // --- is anything playing at all ----------------------------------------

    if (m_quick < m_settings.silenceLevel) {
        m_quietForMs += byMs;
    } else {
        m_quietForMs = 0.0;
    }

    const bool silent = m_quietForMs >= kSilentForMs;

    // Silence is not a quiet passage, so the song's range is not allowed to
    // collapse onto it: a record that ends is a record whose floor would
    // otherwise walk all the way down to nothing and make the first note of
    // the next one a drop.
    if (!silent) {
        // The first thing heard is not a swell out of nothing. Starting the
        // averages and the range where the music already is means a passage
        // that begins at a level reads as that level, rather than as thirty
        // seconds of crescendo that never happened.
        if (!m_heardAnything) {
            m_quick = energy;
            m_steady = energy;
            m_slow = energy;
            m_quiet = energy;
            m_loud = energy;
            m_heardAnything = true;
        }

        m_loud = followed(m_loud, m_quick, m_quick > m_loud ? kRangeFollowsOverMs : longMs, byMs);
        m_quiet =
            followed(m_quiet, m_quick, m_quick < m_quiet ? kRangeFollowsOverMs : longMs, byMs);
    }

    // --- how loud this is, for this song ------------------------------------

    const double span = std::max(m_loud - m_quiet, kLeastSpan);
    const double intensity = clamped((m_quick - m_quiet) / span);

    // --- held or struck -----------------------------------------------------

    // How much the spectrum is moving for how much of it there is. The
    // division is what makes it about the sound rather than about the
    // volume: a loud pad moves slowly and a quiet hi-hat does not.
    const double moving = jump / std::max(energy, 0.02);
    m_struck = followed(m_struck, moving, shortMs * 0.4, byMs);

    if (!silent) {
        m_struckLoud = followed(
            m_struckLoud, m_struck, m_struck > m_struckLoud ? kRangeFollowsOverMs : longMs, byMs);
        m_struckQuiet = followed(
            m_struckQuiet, m_struck, m_struck < m_struckQuiet ? kRangeFollowsOverMs : longMs, byMs);
    }

    // Held sound and struck sound differ by a lot more than a twentieth, so
    // the floor under this one is in the ratio's own units rather than a
    // share of anything.
    const double struckSpan = std::max(m_struckLoud - m_struckQuiet, 0.02);
    const double character = clamped((m_struck - m_struckQuiet) / struckSpan);

    // How hard it is being hit, as opposed to how much of what there is is
    // hitting. The same three-window treatment as the energy, because the
    // question asked of it is the same one.
    m_hitQuick = followed(m_hitQuick, jump, shortMs * kQuickShare, byMs);
    m_hitSteady = followed(m_hitSteady, jump, shortMs, byMs);

    if (!silent) {
        if (m_hitLoud <= 0.0 && m_hitQuiet <= 0.0) {
            m_hitQuick = jump;
            m_hitSteady = jump;
            m_hitQuiet = jump;
            m_hitLoud = jump;
        }

        m_hitLoud = followed(
            m_hitLoud, m_hitQuick, m_hitQuick > m_hitLoud ? kRangeFollowsOverMs : longMs, byMs);
        m_hitQuiet = followed(
            m_hitQuiet, m_hitQuick, m_hitQuick < m_hitQuiet ? kRangeFollowsOverMs : longMs, byMs);
    }

    // --- a swell ------------------------------------------------------------

    // The seconds pulling away from the half-minute. A build-up is energy
    // that has been climbing long enough for the slow average not to have
    // caught up with it, which is exactly what a swell is and exactly what
    // a single loud bar is not.
    const double climbing = (m_steady - m_slow) / span;
    const double climbingNow = clamped(climbing / (kBuildUpSpan / m_settings.buildUpSensitivity));

    m_buildUp = followed(m_buildUp, climbingNow, kBuildUpOverMs, byMs);
    const double buildUp = clamped(m_buildUp);

    // --- and the drop -------------------------------------------------------

    if (m_dropHeldMs > 0.0) {
        m_dropHeldMs = std::max(0.0, m_dropHeldMs - byMs);
    }

    // Only once, and not again until it has calmed down. Without this a
    // chorus is a drop on every bar of itself.
    if (!m_armed && intensity < kDropRearmsBelow) {
        m_armed = true;
    }

    // What it was doing just before: either quiet, or climbing. A drop out
    // of nowhere in the middle of a steady loud passage is a cymbal.
    const double before = clamped((m_steady - m_quiet) / span);
    // How calm it has to have been scales with the sensitivity too. Turning
    // it up should mean finding the quieter arrivals as well as the gentler
    // ones, not finding the same ones twice.
    const bool wasCalm = before < kDropAfterCalm * m_settings.dropSensitivity || buildUp > 0.5;

    const double surge = (m_quick - m_steady) / span;

    const double hitSurge = (m_hitQuick - m_hitSteady) / std::max(m_hitSteady, kLeastHit);

    const bool landed = m_armed && !silent && m_heardAnything && wasCalm &&
                        surge > kDropJump / m_settings.dropSensitivity &&
                        hitSurge > kDropHit / m_settings.dropSensitivity && intensity > 0.6;

    qCInfo(logMusic,
           "surge %.3f (needs %.3f)  hitting %.3f (needs %.3f)  intensity %.3f  "
           "calm %d  armed %d  build %.3f",
           surge,
           kDropJump / m_settings.dropSensitivity,
           hitSurge,
           kDropHit / m_settings.dropSensitivity,
           intensity,
           wasCalm ? 1 : 0,
           m_armed ? 1 : 0,
           buildUp);

    if (landed) {
        m_justDropped = true;
        m_armed = false;
        m_dropHeldMs = kDropHoldMs;

        // How hard it was: how far it jumped, over how far it could have.
        m_state.drop = clamped(0.5 + 0.5 * (surge - kDropJump) / std::max(1.0 - kDropJump, 1e-4));
    } else if (m_dropHeldMs <= 0.0) {
        m_state.drop = 0.0;
    }

    m_state.intensity = intensity;
    m_state.character = character;
    m_state.buildUp = buildUp;
    m_state.silent = silent;
}

core::MusicState MusicStateAnalyser::state() const {
    return m_state;
}

bool MusicStateAnalyser::justDropped() const {
    return m_justDropped;
}

}  // namespace lw::audio
