#pragma once

#include "core/i_rhythm_source.h"
#include "style/drum_hits.h"

#include <QString>
#include <QtGlobal>

namespace lw::style {

// How many particles a ring is made of.
//
// Three steps rather than a number, because the difference between four
// thousand and five thousand is nothing anybody can see, and the difference
// between four thousand and forty thousand is what a machine can carry.
enum class RingQuality {
    Low,
    Medium,
    High,
};

[[nodiscard]] QString nameOfRingQuality(RingQuality quality);
[[nodiscard]] RingQuality ringQualityFromName(const QString& name);

// How many particles that is.
[[nodiscard]] int particlesIn(RingQuality quality);

// How a ring behaves.
struct RingSettings {
    RingQuality quality = RingQuality::Medium;

    // How far across the screen the ring sits, as a share of the screen's
    // height, and how wide the band of smoke around that circle is.
    qreal radius = 0.26;
    qreal spread = 0.08;

    // How far the smoke wanders from where it would otherwise sit, and how
    // quickly that wandering moves.
    qreal drift = 0.5;
    qreal swirl = 0.5;

    // How much a beat pushes the ring out. None of it is a ring that only
    // breathes; all of it is a ring that answers every drum.
    qreal beat = 0.5;

    [[nodiscard]] bool isUsable() const;
};

// A ring of smoke that breathes with the music.
//
// Nothing here is a particle. What a particle does is the same thing for all
// of them and is worked out as it is drawn; what is worked out here is the
// handful of numbers that say what the whole ring is doing — how far out it
// is pushed, how far the smoke has spread, how far round its slow breath has
// gone, and how far the wandering has travelled.
//
// That split is the whole design. Forty thousand particles cannot be moved
// one at a time sixty times a second by anything, and they do not need to
// be: they are laid out once and displaced by a function of where they are
// and what time it is. These are the numbers that function is given.
//
// There is no drawing here and no clock of its own: it is moved on by
// whoever is drawing it, by however long has passed.
class ParticleRing {
public:
    // How quickly the ring answers a beat and how slowly it lets go of it.
    // Fast in, slow out: a ring that fell back as fast as it swelled would
    // flicker rather than breathe.
    static constexpr int kSwellMs = 110;
    static constexpr int kSettleMs = 900;

    // And the smoke, which spreads more slowly than the ring moves and
    // takes longer to gather itself again.
    static constexpr int kSpreadMs = 260;
    static constexpr int kGatherMs = 1600;

    // How fast the slow breath goes round, in turns a second. Slow on
    // purpose: this is a wallpaper, not a light show.
    static constexpr qreal kBreathsPerSecond = 0.08;

    // How much of the ring's size the breath alone moves, with nothing
    // playing at all.
    static constexpr qreal kBreathShare = 0.035;

    // How fast the wandering travels at rest, and how much faster the music
    // can push it.
    static constexpr qreal kDriftPerSecond = 0.045;
    static constexpr qreal kDriftFromMusic = 0.09;

    ParticleRing() = default;

    void configure(const RingSettings& settings);
    [[nodiscard]] RingSettings settings() const;

    // Everything back to its quietest. Not to nothing: a ring at rest is
    // still a ring.
    void reset();

    // Moves it on. An inactive source is silence: the ring settles to its
    // breath and stays there.
    void advance(const core::RhythmFrame& frame, bool active, int elapsedMs);

    // How far the ring is pushed out beyond where it sits, as a share of its
    // own radius. Never nothing: the breath is always there.
    [[nodiscard]] qreal swell() const;

    // How far the smoke has spread beyond the band it sits in, as a share of
    // that band.
    [[nodiscard]] qreal spread() const;

    // How far the wandering has travelled. What the noise is sampled at, so
    // the smoke keeps moving while the music holds still.
    [[nodiscard]] qreal drift() const;

    // What the three parts of the sound are doing, already followed, for
    // whatever wants to colour or weight the smoke by them.
    [[nodiscard]] qreal low() const;
    [[nodiscard]] qreal middle() const;
    [[nodiscard]] qreal high() const;

    // True while the ring is as quiet as it goes and nothing is feeding it.
    // A ring is never still — it breathes — so this asks whether the music
    // has let go of it rather than whether it has stopped moving.
    [[nodiscard]] bool isAtRest() const;

private:
    RingSettings m_settings;

    qreal m_swell = 0.0;
    qreal m_spread = 0.0;

    qreal m_low = 0.0;
    qreal m_middle = 0.0;
    qreal m_high = 0.0;

    // The drums, told apart: the kick pushes the ring out, the snare spreads
    // the smoke, the hi-hat is the top of the sound flaring.
    DrumHits m_drums;

    qreal m_breath = 0.0;
    qreal m_drift = 0.0;

    bool m_fed = false;
};

}  // namespace lw::style
